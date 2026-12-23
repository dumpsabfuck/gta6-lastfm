#include <doctest/doctest.h>
#include <nlohmann/json.hpp>
#include <pengvin_mod.h>

#include <dlfcn.h>

#include <map>
#include <string>
#include <string_view>

using nlohmann::json;

namespace {

std::map<std::string, json> events; // the last one of each
pengvin_event_fn on_ready = nullptr;

std::string to_string(pengvin_utf8_t text)
{
    return {reinterpret_cast<const char*>(text.data), text.len};
}

uint64_t subscribe(uintptr_t, pengvin_utf8_t name, pengvin_event_fn callback, uintptr_t)
{
    CHECK(to_string(name) == "vise:ready");
    on_ready = callback;
    return 1;
}

bool unsubscribe(uintptr_t, uint64_t)
{
    on_ready = nullptr;
    return true;
}

bool emit(uintptr_t, pengvin_utf8_t name, pengvin_utf8_t payload, uint32_t)
{
    events[to_string(name)] = json::parse(to_string(payload));
    return true;
}

} // namespace

TEST_CASE("the mod tells VISE where its plugin and scripts are, and again when VISE is ready")
{
    void* library = dlopen(LASTFM_LIBRARY, RTLD_NOW | RTLD_LOCAL);
    REQUIRE(library);
    const auto entry = reinterpret_cast<pengvin_mod_entry_fn>(dlsym(library, PENGVIN_MOD_ENTRY_SYMBOL));
    REQUIRE(entry);

    pengvin_host_api_t host{};
    pengvin_mod_callbacks_t callbacks{};
    host.abi_version = PENGVIN_MOD_ABI_VERSION;
    host.size = sizeof host - 8; // an older one
    CHECK_FALSE(entry(&host, &callbacks));

    host.size = sizeof host;
    host.mod_dir = PENGVIN_UTF8_LIT("/mods/a \"folder\"");
    host.events = {0, subscribe, unsubscribe, emit};
    REQUIRE(entry(&host, &callbacks));
    CHECK(callbacks.overlay); // or the line wouldn't show

    const auto check_events = [] {
        CHECK(events["vise:register_scripts"] == json{{"name", "lastfm"}, {"dir", "/mods/a \"folder\"/scripts"}});
        CHECK(events["vise:register_plugin"]["dir"] == "/mods/a \"folder\"");
        CHECK(std::stoull(events["vise:register_plugin"]["init"].get<std::string>(), nullptr, 16) != 0);
        CHECK(std::stoull(events["vise:register_plugin"]["shutdown"].get<std::string>(), nullptr, 16) != 0);
    };
    check_events();
    events.clear();
    REQUIRE(on_ready);
    on_ready(0, {}, {});
    check_events();

    callbacks.tick(callbacks.user, 1, 0.016, true); // before VISE starts the plugin
    callbacks.shutdown(callbacks.user);
    CHECK_FALSE(on_ready);
}
