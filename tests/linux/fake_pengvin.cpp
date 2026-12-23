#include "fake_pengvin.hpp"

#include "linux/host.hpp"

#include <fcntl.h>
#include <setjmp.h>
#include <signal.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>

namespace {

sigjmp_buf way_back;

void on_fault(int signal)
{
    siglongjmp(way_back, signal);
}

bool run_guarded(uintptr_t, pengvin_guarded_fn function, uintptr_t arg, uint32_t*, uintptr_t*)
{
    struct sigaction ours{};
    struct sigaction before{};
    ours.sa_handler = on_fault;
    sigaction(SIGSEGV, &ours, &before);
    const bool is_safe = sigsetjmp(way_back, 1) == 0;
    if (is_safe) {
        function(arg);
    }
    sigaction(SIGSEGV, &before, nullptr);
    return is_safe;
}

bool read_memory(uintptr_t address, uint8_t* out, size_t size)
{
    const iovec to{out, size};
    const iovec from{reinterpret_cast<void*>(address), size};
    return process_vm_readv(getpid(), &to, 1, &from, 1, 0) == static_cast<ssize_t>(size);
}

// There is no game, so all the memory is ours.
bool query_region(uintptr_t, uintptr_t address, pengvin_memory_region_t* region)
{
    region->owner = PENGVIN_REGION_OWNER_HOST;
    region->base = address;
    region->region_size = uint64_t{1} << 46;
    return true;
}

int32_t run_program(uintptr_t, const pengvin_program_run_t* run, pengvin_program_started_t* started)
{
    fake_pengvin.flags.push_back(run->flags);
    fake_pengvin.arguments.assign(run->argv, run->argv + run->argc);
    if (run->flags == PENGVIN_PROGRAM_NETWORK && fake_pengvin.network_problem != 0) {
        return fake_pengvin.network_problem;
    }

    std::vector<char*> command;
    for (std::string& argument : fake_pengvin.arguments) {
        command.push_back(argument.data());
    }
    command.push_back(nullptr);

    int output[2], errors[2], failure[2];
    if (pipe2(output, O_CLOEXEC) != 0 || pipe2(errors, O_CLOEXEC) != 0 || pipe2(failure, O_CLOEXEC) != 0) {
        return errno;
    }
    const pid_t child = fork();
    if (child == 0) {
        dup2(run->input, STDIN_FILENO);
        dup2(output[1], STDOUT_FILENO);
        dup2(errors[1], STDERR_FILENO);
        execvp(command[0], command.data());
        const int problem = errno;
        [[maybe_unused]] const auto written = write(failure[1], &problem, sizeof problem);
        _exit(127);
    }
    close(output[1]);
    close(errors[1]);
    close(failure[1]);

    int problem = 0;
    if (read(failure[0], &problem, sizeof problem) <= 0) { // it closes when the program starts
        problem = 0;
    }
    close(failure[0]);
    if (problem != 0) {
        waitpid(child, nullptr, 0);
        close(output[0]);
        close(errors[0]);
        return problem;
    }
    started->output = output[0];
    started->errors = errors[0];
    return 0;
}

const bool is_installed = [] {
    signal(SIGCHLD, SIG_IGN); // no one waits for the programs
    lastfm::pengvin.memory.read = read_memory;
    lastfm::pengvin.memory_ext.run_guarded = run_guarded;
    lastfm::pengvin.regions.query = query_region;
    lastfm::pengvin.programs.run = run_program;
    return true;
}();

} // namespace
