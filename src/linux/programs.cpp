#include "programs.hpp"

#include "host.hpp"

#include <poll.h>
#include <sys/mman.h>

#include <cerrno>
#include <iterator>

namespace lastfm {

namespace {

// In memory, so it never touches the disk.
FileDescriptor make_input(const std::string& text)
{
    FileDescriptor input(memfd_create("lastfm", MFD_CLOEXEC));
    for (std::size_t written = 0; input && written < text.size();) {
        // Leaves the position at the start, where the program will read from.
        const ssize_t count = pwrite(input.get(), text.data() + written, text.size() - written,
            static_cast<off_t>(written));
        if (count > 0) {
            written += static_cast<std::size_t>(count);
        } else if (count == 0 || errno != EINTR) {
            return FileDescriptor();
        }
    }
    return input;
}

} // namespace

std::optional<Program> start_program(std::span<const char* const> command, const std::string& text)
{
    const FileDescriptor input = make_input(text);
    if (!input) {
        return std::nullopt;
    }

    pengvin_program_run_t run{};
    run.size = sizeof run;
    run.argc = static_cast<uint32_t>(command.size());
    run.argv = command.data();
    run.input = input.get();
    run.flags = PENGVIN_PROGRAM_NETWORK;
    pengvin_program_started_t started{};
    started.size = sizeof started;

    const auto& programs = pengvin.programs;
    int problem = programs.run(programs.ctx, &run, &started);
    if (problem == ENETUNREACH) { // all of PengVIn is without a network, and the program may have its own way out
        run.flags = 0;
        problem = programs.run(programs.ctx, &run, &started);
    }
    if (problem != 0) {
        return std::nullopt;
    }
    return Program{FileDescriptor(started.output), FileDescriptor(started.errors)};
}

std::optional<std::string> read_output(const Program& program, std::size_t limit, std::chrono::milliseconds patience)
{
    using Clock = std::chrono::steady_clock;
    const auto deadline = Clock::now() + patience;

    std::string output;
    pollfd files[] = {{program.output.get(), POLLIN, 0}, {program.errors.get(), POLLIN, 0}};
    for (;;) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now()).count();
        if (left <= 0) {
            return std::nullopt;
        }
        if (poll(files, std::size(files), static_cast<int>(left)) < 0) {
            if (errno == EINTR) {
                continue;
            }
            return std::nullopt;
        }

        for (pollfd& file : files) {
            if (file.fd < 0 || file.revents == 0) {
                continue;
            }
            const bool is_output = &file == &files[0];
            char buffer[8192];
            const ssize_t count = read(file.fd, buffer, sizeof buffer);
            if (count > 0) {
                if (is_output) { // the errors are only read so that the program never waits for us
                    output.append(buffer, static_cast<std::size_t>(count));
                }
            } else if (count == 0 && is_output) {
                return output;
            } else if (count == 0) {
                file.fd = -1;
            } else if (errno != EINTR) {
                return std::nullopt;
            }
        }
        if (output.size() > limit) {
            return std::nullopt;
        }
    }
}

} // namespace lastfm
