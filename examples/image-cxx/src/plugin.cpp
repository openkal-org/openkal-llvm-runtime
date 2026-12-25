// A plugin with a C++ run-time of its own (../plugin), and what becomes of an exception that leaves it. It is
// a foreign one to this run-time: it unwinds the frames of both images, `catch (...)' alone catches it, and
// it keeps the image it came from.
#include <dlfcn.h>
#include <link.h>
#include <exception>
#include <initializer_list>
#include <stdexcept>

#include "check.h"

namespace {

constexpr const char* kPlugin = "libplug.okso";

struct Plugin {
    void* image = dlopen(kPlugin, RTLD_NOW);
    template <class F> F* get(const char* name) const { return reinterpret_cast<F*>(dlsym(image, name)); }
};

// Whether the process has the plugin still. Opening is also the moment an image goes that was let go by a
// function of its own.
bool is_there() {
    void* const held = dlopen(kPlugin, RTLD_NOW | RTLD_NOLOAD);
    if (held) dlclose(held);
    return held != nullptr;
}

int images() {
    int n = 0;
    dl_iterate_phdr([](dl_phdr_info*, size_t, void* p) { ++*static_cast<int*>(p); return 0; }, &n);
    return n;
}

struct Frame { int& left; ~Frame() { ++left; } };

// 1 for one that was caught by a type of this run-time, 2 for one that was not.
int caught(void (*thrower)(), int& left) {
    try { const Frame f{ left }; thrower(); }
    catch (const std::exception&) { return 1; }
    catch (const char*) { return 1; }
    catch (...) { return 2; }
    return 0;
}

}  // namespace

void a_plugin_of_its_own() {
    Plugin p;
    check(p.image != nullptr, "a plugin with a run-time of its own is opened");
    if (!p.image) return;
    int left = 0;
    check(p.get<int()>("plug_catches_its_own")() == 1, "it catches an exception of its own by its type");
    bool foreign = true;
    for (const char* name : { "plug_throw", "plug_throw_text", "plug_throw_again", "plug_throw_kept" })
        foreign = foreign && caught(p.get<void()>(name), left) == 2;
    check(foreign, "one that leaves it is caught here, by no type");
    check(left == 4 && p.get<int()>("plug_left")() == 5, "it unwound the frames of both");
    check(p.get<int()>("plug_uncaught")() == 0 && std::uncaught_exceptions() == 0, "and neither counts it as in flight any more");

    bool stayed = false;
    try { p.get<void()>("plug_throw")(); }
    catch (...) {
        dlclose(p.image);
        stayed = is_there();
    }
    check(stayed, "a plugin that is closed while its exception is handled stays");
    check(!is_there(), "and goes when it has been");

    const int before = images();
    int cycles = 0;
    for (int i = 0; i < 200; ++i) {
        Plugin again;
        if (again.image && caught(again.get<void()>("plug_throw_kept"), left) == 2) ++cycles;
        if (again.image) dlclose(again.image);
    }
    check(cycles == 200 && !is_there() && images() == before, "two hundred times over");
}
