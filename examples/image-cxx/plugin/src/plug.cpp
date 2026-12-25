// What the program calls in the plugin. Each lets an exception out, which an interface of a plugin does
// not do on purpose: the program then sees what became of it.
#include <exception>
#include <stdexcept>
#include <string>

#define PLUG extern "C" __attribute__((visibility("default")))

namespace {
int left = 0;                                  // the frames an exception left through here
struct Frame { ~Frame() { ++left; } };

struct Own : std::runtime_error {              // its table of functions and its destructor are this image's
    using std::runtime_error::runtime_error;
    const char* what() const noexcept override { return "the plugin's own"; }
};
}

PLUG void plug_throw() { const Frame f; throw Own(std::string(100, 'x')); }

PLUG void plug_throw_text() { const Frame f; throw "text of the plugin"; }

// Caught here, and let out again.
PLUG void plug_throw_again() {
    try { plug_throw(); }
    catch (const Own&) { throw; }
}

// Kept, and thrown from where it is kept.
PLUG void plug_throw_kept() {
    std::exception_ptr kept;
    try { plug_throw(); }
    catch (...) { kept = std::current_exception(); }
    std::rethrow_exception(kept);
}

PLUG int plug_left() { return left; }

PLUG int plug_uncaught() { return std::uncaught_exceptions(); }

// An exception of the plugin's in the plugin, by its type.
PLUG int plug_catches_its_own() {
    try { plug_throw(); }
    catch (const std::runtime_error& e) { return std::string(e.what()) == "the plugin's own"; }
    return 0;
}
