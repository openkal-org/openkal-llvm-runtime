// The C++ runtime in an ok image: each line is one observation, and the last
// counts the ones that did not hold.
#include "check.h"

import std;

namespace { int failures = 0; }

void check(bool held, const char* what) {
    std::println("{} {}", held ? "  ok  " : "  FAIL", what);
    if (!held) ++failures;
}

namespace {
thread_local int tl = 7;
std::atomic<int> tls_dtor_ran{0};
struct TlsProbe { int v; ~TlsProbe() { tls_dtor_ran.store(v); } };
}

int main(int argc, char** argv) {
    check(argc >= 1 && std::string_view(argv[0]).ends_with(".oke"), "the image is told its own name");

    bool caught = false;
    try { throw std::runtime_error("thrown"); }
    catch (const std::exception& e) { caught = std::string_view(e.what()) == "thrown"; }
    check(caught, "an exception is caught by its base class");

    int seen = 0;
    std::thread t([&] { seen = tl; tl = 99; });
    t.join();
    check(seen == 7 && tl == 7, "a thread has its own thread-local variable");

    // A thread_local with a destructor needs `__cxa_thread_atexit`, which the
    // image's runtime provides; the image would not link without it.
    std::thread d([] { thread_local TlsProbe p{7}; (void)p; });
    d.join();
    check(tls_dtor_ran.load() == 7, "a thread_local's destructor runs when its thread ends");

    std::map<std::string, int> m{{"a", 1}, {"b", 2}};
    std::vector<int> v(100);
    std::iota(v.begin(), v.end(), 1);
    check(m.at("b") == 2 && std::accumulate(v.begin(), v.end(), 0) == 5050, "the containers and algorithms");

    check(std::format("{:>6.2f}", 3.14159) == "  3.14", "formatting a floating-point value");

    // --- names beneath a volume (openkal-llvm-runtime#64) -------------------
    //
    // The C library names a file on a system with volumes `D:/...` and takes
    // `X:/` as a root. The same name is absolute to std::filesystem, and the
    // working directory is absolute on every system.
    {
        namespace fs = std::filesystem;
        const fs::path v = "D:/a/b.txt";
        check(v.is_absolute() && v.root_name() == "D:" && v.root_directory() == "/", "`D:/a/b.txt' has a root name and a root directory");
        check(v.relative_path() == "a/b.txt" && v.parent_path() == "D:/a" && v.filename() == "b.txt", "and decomposes beneath it");
        std::vector<std::string> forward, backward;
        for (const auto& e : v) forward.push_back(e.string());
        for (auto it = v.end(); it != v.begin();) backward.insert(backward.begin(), (--it)->string());
        check(forward == std::vector<std::string>{"D:", "/", "a", "b.txt"} && backward == forward, "its elements are the same read either way");
        check(!fs::path("D:").is_absolute() && fs::path("D:").root_name().empty(), "`D:' without a separator is an ordinary name");
        check(!fs::path("D:x").is_absolute(), "`D:x' is relative");
        check((fs::path("x") / "D:/y") == "D:/y" && fs::path("x").append(std::string("D:/y")) == "D:/y", "appending an absolute volume name replaces the path");
        check(fs::path("D:/a/b").lexically_relative("D:/a") == "b" && fs::path("/a/b").is_absolute(), "a name relative to a volume, and `/' unchanged");
        std::error_code cwd_ec;
        const fs::path cwd = fs::current_path(cwd_ec);
        check(!cwd_ec && cwd.is_absolute(), "the working directory is absolute");
        check(fs::absolute(cwd, cwd_ec) == cwd && !cwd_ec, "absolute() of it is itself");
        const fs::path can = fs::canonical(cwd, cwd_ec);
        check(!cwd_ec && can.is_absolute(), "canonical() of it succeeds");
        // 0.19.2: a builder that appends element by element keeps the volume.
        check((fs::path("D:/a") / "/b") == "D:/b" && (fs::path("D:/a") / fs::path("/b")) == "D:/b"
                  && fs::path("D:/a").append(std::string("/b")) == "D:/b", "a rooted name appended beneath a volume keeps it");
        check(fs::path("D:/a/./b/../c").lexically_normal() == "D:/a/c" && fs::path("D:/").lexically_normal() == "D:/",
              "lexically_normal() keeps the volume");
        check((fs::path("/a") / "/b") == "/b" && fs::path("/a/../b").lexically_normal() == "/b", "and `/' is unchanged");
        const fs::path missing = cwd / "openkal-no-such-name" / "." / "x";
        const fs::path weak = fs::weakly_canonical(missing, cwd_ec);
        check(!cwd_ec && weak.is_absolute() && weak.root_name() == cwd.root_name(), "weakly_canonical() keeps the working directory's volume");
        // 0.22.1: beneath a volume either separator separates, as the C library reads it.
        const fs::path w = "C:\\Users\\x\\b.txt";
        check(w.is_absolute() && w.root_name() == "C:" && w.root_directory() == "\\", "`C:\\Users\\x\\b.txt' has a root name and a root directory");
        check(w.filename() == "b.txt" && w.parent_path() == "C:\\Users\\x" && w.relative_path().string() == "Users\\x\\b.txt",
              "and decomposes on the backslash");
        check((fs::path("x") / "C:\\b") == "C:\\b" && fs::path("x").append(std::string("C:\\b")) == "C:\\b"
                  && (fs::path("D:/a") / "C:\\b") == "C:\\b", "appending one replaces the path");
        check(fs::path("C:\\a\\b").lexically_relative("C:\\a") == "b" && fs::path("C:/a\\b").filename() == "b",
              "a name relative to it, and the two spellings mixed");
        check(fs::path("a\\b").filename() == "a\\b" && !fs::path("\\a").is_absolute() && !fs::path("C:\\").root_name().empty(),
              "a backslash beneath no volume is an ordinary character");
        // 0.22.2: the normal form writes the root directory as `/` whichever separator wrote it.
        check(fs::path("C:\\Users\\x\\.\\y").lexically_normal().string() == "C:/Users/x/y"
                  && fs::path("C:/a\\..\\b").lexically_normal().string() == "C:/b",
              "lexically_normal() of a name beneath a volume has `/' for its root directory");
        // 0.22.3: the root of a name beneath a volume is the volume and its root directory, and the
        // root is its own parent (mcpp-community/mcpp#1120: the root of `D:/a` was `/`).
        check(fs::path("D:/a").root_path() == fs::path("D:/") && fs::path("D:/").root_path() == fs::path("D:/")
                  && fs::path("D:/").parent_path() == fs::path("D:/") && fs::path("/a").root_path() == fs::path("/"),
              "root_path() of a name beneath a volume keeps the volume, and the root is its own parent");
        // 0.23.1: a name put together from its elements is the name.
        const auto rebuilt = [](const fs::path& p) { fs::path r; for (const auto& e : p) r /= e; return r.string(); };
        check(rebuilt("D:/a/b.txt") == "D:/a/b.txt" && rebuilt("C:\\Users\\x") == "C:\\Users/x" && rebuilt("/a/b") == "/a/b"
                  && rebuilt("D:x/y") == "D:x/y" && fs::path("D:").append(std::string("/a")) == "D:/a",
              "a name beneath a volume rebuilt from its elements keeps the volume");
    }

    types_of_one_unit();
    a_plugin_of_its_own();

    std::println("-- failures: {} --", failures);
    return failures ? 1 : 0;
}
