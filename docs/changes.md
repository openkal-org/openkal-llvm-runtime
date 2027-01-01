# openkal-llvm-runtime: what each version changed

Newest first, as the README kept them before it was shortened; the README states the current release.

## Nothing beneath the stack pointer (0.23.2)

In an image on x86-64 the run-time is compiled without a red zone, the 128 bytes beneath the stack pointer that the convention gives a
function which calls none. From openkal 0.27.12 on a program is interrupted where it computes, and Windows writes there as it does so.
Nothing else changes, and what was built with 0.23.1 runs as it did.

## A name taken apart is put together again (0.23.1)

`fs::path("C:/Users/x")` rebuilt from its elements was `/Users/x`. `X:` is a root name only with the separator after
it, so the first element, standing alone, is an ordinary name, and the root directory appended to it replaced it; a
root directory written as `\` was joined as a file's name instead. 0.19.2 kept the volume where the left side already
had its separator. The loss shows on Windows alone, and only from a working directory on another drive: `/Users/x` is
the same file from the same one (measured: xlings 2026.12.28.1 found the packages of a home on `C:` from `C:` and not
from `D:`). `X:` with a rooted name after it is now that volume, on every system, as `X:/a` is a rooted name on every
system. The probes state it as an eighth result.

## C++ across the images of a process (0.23.0)

Over openkal-musl 0.32, whose C library shares the one loader of the process. A process may hold several ok
images, and each has its own definition of what two of them name: a loader merges none.

- **A type is its name.** In an image `std::type_info` compares names, so images that share the run-time agree
  on the type of a class each was compiled with: an exception is caught by it, and `dynamic_cast`, `std::any`
  and `std::type_index` answer the same. A type of one translation unit --- in an unnamed namespace, or in a
  function declared static --- has the name of another unit's and compares by where it lies. On Windows names
  were compared already, and two such types were one.
- **An exception keeps the image that threw it** until it is destroyed (openkal-musl, `okm_image.h`). A plugin
  that is closed while its exception is handled, or kept by a `std::exception_ptr`, stays until then.
- **An exception of another run-time is a foreign one.** Images may hold a run-time each, all of one vendor and
  language, which is what the class of an exception states; the function that releases it is of the run-time that
  made it, and that is asked. A foreign exception unwinds the frames of every image, is caught by `catch (...)`
  and by no type, and is released where it was made.
- A thread-local object with a destructor is given to the C library (`__cxa_thread_atexit_impl`). It destroys
  those of a thread it did not start too, and holds the image they are of.
- **One copy for several images.** With the feature `exported` this run-time is compiled to be an image of its own
  that others use: its public names can be exported, and the link that makes the image states which are.
  [libokrt](https://github.com/openkal-org/libokrt) is that image, with the C library.

`examples/image-cxx` states each of these, with a plugin that has a run-time of its own.

## Inside an ok image (0.16.0)

For the target `<arch>-openkal` (openkal SPEC clause 12) the runtime is built
into an **ok image** that `okrun` runs on Linux, macOS and Windows of its
architecture. It takes the Linux selection --- the same C library above
openkal, the same object format and calling convention --- and depends on
`openkal-musl` 0.22.0 without its default `image-builtins` feature, since this
package supplies the compiler runtime itself and a build has one.
`examples/image-cxx` (an exception, a thread with its own thread-local
variable, the containers, formatting) is built once on Linux for both
architectures and run through okrun on four systems in CI.

## Over openkal-musl 0.27.2 (0.18.3)

openkal-musl 0.27.2 selects openkal-ld 0.4.2 for an openkal image. The published
dependency graph therefore uses the same loader version as the platform.
The compiler runtime sources are unchanged.

## Over openkal-musl 0.27.1 (0.18.2)

openkal-musl 0.27.1, over openkal-macos 0.21.3: a hosted program on macOS is given the directories
it was granted. Nothing in this package changes.

## Built with branch protection (0.18.1)

openkal-platform 0.23.0 compiles every unit on aarch64 with `-mbranch-protection=pac-ret+bti`.
compiler-rt's outline atomics (`llvm-generated/outline-atomics`, one file for each instantiation
of `aarch64/lse.S`) include compiler-rt's `assembly.h` by their own path, and `lse.S` then asks
for `"assembly.h"`, which this package's include path answers with libunwind's header of the same
name: it redefined `GNU_PROPERTY` as a number, and the property note compiler-rt writes after the
functions failed to assemble (`3(0xc0000000, 1 | 2 | 0)`: "unexpected token at start of
statement"). Without branch protection the note is empty and the redefinition went unseen. Each
file now states libunwind's guard before it includes `lse.S`, and the objects carry the note an
image's loader reads before it enforces the marks (`aarch64 feature: BTI, PAC`).

## Over openkal-musl 0.27.0 (0.18.0)

openkal-musl 0.27.0, the C library openkal-platform 0.23.0 names: `/dev/null` on every system,
and the system's null device at a started program's position (openkal 0.22); `realpath` answered
by the environment for the whole name, and an image's `dlopen` at its base (openkal 0.23); its
image loader is openkal-image 0.4.0's; a program that gives on the directories it holds, with their
rights; and a snapshot of an image's initialisers, which runs the C++ run-time's own --- the
standard streams, the locale --- once in a boot (openkal-platform 0.23.0's CI starts from one a
program whose initialisers build strings, maps and vectors and whose `main` then throws, starts
threads and destroys their thread-local objects). On PE under clang the C library requires the compiler runtime
this package builds (`mcpp:compiler-runtime=compiler-rt`), which a graph holding this package
supplies. Nothing else changes.

## Over openkal-musl 0.26.1 (0.17.1)

openkal-musl 0.26.1, whose image loader is openkal-image 0.3.1's, the version group openkal-platform
0.21.1 names; nothing else changes.

## Over openkal-musl 0.26.0, and measured (0.17.0)

The C library beneath is openkal-musl 0.26.0: its allocator is mimalloc,
embedded, its anonymous memory is `openkal.region`, its string functions use the
processor's vectors, and a positional read takes no lock. This package depends
on it without the default features (the compiler runtime is this package's) and
names the allocator itself (`malloc-mimalloc`), since 0.26.0 selects exactly one.

**A `thread_local`'s destructor reads its variable on PE and Mach-O.** There a
thread's variables are compiler-rt's emutls blocks, freed by a key created before
the key that runs `thread_local` destructors, and musl runs key destructors in
key order: the destructor read freed memory, which mimalloc overwrites. emutls
now frees the blocks in musl's last round (`llvm/PATCHES.md`, 第七处 第四层).

**What a front end does with the runtime, timed against the system's own**
(`bench/`, the design's L2). Five workloads in the shapes clangd's warm start
spends its time in, written with the standard library alone: an option table
searched by prefix for every argument of 481 command lines (as OptTable parses a
compile command), a map from path strings filled, searched and emptied (as
StringMap), an open-addressing map from pointers (as DenseMap), variable-width
fields written and read back (as a module's bitstream), and posting lists of
three-letter keys built and intersected (as a symbol index). The same source is
built with the system's C++ library, above this runtime, and as an ok image;
`tools/bench-compare.sh` divides, and continuous integration gates at 1.15 times
the system's time. The system's library is built by Clang, as the runtime is,
so that what differs is the runtime (0.17.1): on Linux arm64 the index workload
over libstdc++ took 220 ns per symbol built by GCC 13 and 261 built by Clang,
and the image 237; the build by the system's own compiler is reported beside
the gate. Measured on Linux x86_64 while it was written, the image against the
system's libstdc++ and glibc:

| workload | system | image | ratio |
|---|---|---|---|
| options (per command line) | 3991 ns | 3612 ns | 0.91 |
| stringmap (per element) | 107 ns | 73 ns | 0.68 |
| densemap (per element) | 31 ns | 29 ns | 0.96 |
| bitstream (per field) | 12.4 ns | 12.4 ns | 1.00 |
| index (per symbol) | 157 ns | 139 ns | 0.89 |


## Over openkal-musl 0.27.3 (0.18.4)

openkal-musl 0.27.3 selects openkal-linux 0.24.1 on Linux and openkal-ld 0.4.3
for an image. Linux confinement requires Landlock ABI 3 to enforce read-only
grants against raw file truncation. The runtime implementation is unchanged.

## An image asks for the suspension primitive (0.20.3)

In an ok image `std::atomic::wait` and `notify` import `kal_task_wait` and
`kal_task_wake` weakly (`OPENKAL_HAS_TASK=2`, SPEC 12.4): an image is run by a
loader on the implementation of whatever machine runs it, a firmware among them.
Where the two names are bound the wait suspends as before; where they are not,
the wait returns and the caller polls, as in the configuration without
`openkal.task`. The image's requirements then name no `openkal.task` on this
library's account. With openkal-musl 0.29.6, which does the same for its own
optional interfaces, an image that uses neither files nor processes nor threads
requires only `openkal.abort`, `openkal.env`, `openkal.memory`, `openkal.stream`
and `openkal.time`. The libraries built for a known implementation are unchanged.

## UEFI, and the PE container (0.20.3)

Every question this package asked of Windows was a question about PE: the
compiler-rt sources of the container, emulated TLS, libunwind's register record
and its search for the unwind tables. They are now selected by
`cfg(object-format = "pe")` (mcpp 2026.11.13.1) and the private define
`OPENKAL_TARGET_PE`, so `x86_64-uefi`, a platform's PE row, is served as Windows
is. `__libunwind_config.h`, which a consumer's compile reads without this
package's defines, learns the container from `port/include-pe/__openkal_target_pe.h`,
a directory on the PE rows' include line alone. Where the implementation beneath
states its interfaces and `openkal.task` is not among them (openkal-uefi),
`OPENKAL_HAS_TASK` is 0 by `cfg(not(interface = "openkal.task"))`. This release
requires mcpp 2026.11.13.1.

## DOS (0.20.3; technical experiment only)

`i686-dos-musl`, a platform's row over openkal-dos, takes the Linux selection of
compiler-rt, the allocator of a bare machine (`malloc-mallocng`) and two
differences. compiler-rt's `emutls.c` is built: the row compiles with
`-femulated-tls`, there being no thread register the toolchain can address, and
nothing else answers `__emutls_get_address` (on Linux the access is the thread
register's, and in an ok image openkal-musl answers it). And the `__bf16`
conversions stay out: the row's processor is the 486 (`-march=i486`; DOSBox
Staging executes no CMPXCHG8B), which has no SSE2. The same holds for `i686-openkal`, the ok image of i386, which
openkal-platform 0.28.0 compiles for the 486 too; `i686-linux-musl` keeps the
toolchain's processor and the conversions.

## i686 (0.20.2)

Built for `i686-linux-musl` above openkal-musl and openkal-linux on i386
(openkal 0.25.1, clause 5.5), the selection of compiler-rt differs from the
sixty-four bit one in two files. The x87 routines (`*xf*.c`, `*xc3.c`, the 80-bit
`long double`) are kept, as on x86_64: the type is real on i386 too. And
`atomic.c` is compiled: a sixty-four bit atomic on an object the compiler cannot
prove eight-byte aligned --- an `int64_t` field of a structure, which i386 aligns
to four --- is the call `__atomic_load` rather than an instruction, and the
embedded allocator's statistics make such loads (measured: `undefined symbol:
__atomic_load`). It takes its own locks and calls nothing of the system. Measured
locally above the family's i386 branches: a C++23 program with `import std`, an
exception, four `std::jthread`s, `std::format` of sixty-four bit values and a
file stream ran, and the openkal conformance suite held every observation it
made (407, none did not, the five not observed being x86_64's five).

## OpenKal 0.27 dependency group

Runtime 0.22.3 answers the root of a name beneath a volume as the volume and its
root directory. `X:` is a root name only with the separator after it, so
`root_path`, which joined `root_name()` and the root directory as POSIX joins
names, appended `/` to `D:` taken alone and kept `/`: the root of `D:/a` was `/`,
while `D:/` is its own parent. A walk upward that ended where a name equalled its
root never ended beneath a volume, and mcpp's image spun in its plan on Windows
for a compiler named `D:/...` (mcpp-community/mcpp#1120); a name derived from the
root lost its volume. The overlay of `__filesystem/path.h` answers the root as
written, which for a name without a volume is its root directory, as before. The
probes state it as a seventh result.

Runtime 0.22.2 writes the root directory of a normalized name as `/`, whichever
separator wrote it. With 0.22.1 reading `\` beneath a volume as a separator, the
root directory of `C:\Users\x` is `\`, and `lexically_normal` took that part for a
filename: `C:\Users\x` became `C:/\Users/x`, a name the C library reads but no
comparison or `relative` agrees with; `weakly_canonical` and `absolute` end in it.
The probes state it as a sixth result.

Runtime 0.22.1 reads either separator beneath a volume, as openkal-musl 0.27.0
does: `C:\Users\x` has the root name `C:` and a root directory, and decomposes
on the backslash, so a name the system an image runs on gives it (an argument,
a variable) is absolute to `std::filesystem` as it is to the C library. Read
with `/` alone it was one relative element, and `absolute` put the working
directory before it: an image on Windows named files that do not exist. A
backslash in a name beneath no volume stays an ordinary character. Both probes
state five results (the root, the decomposition, the append, the relative name
with the two spellings mixed, the ordinary character); without the change the
five fail on Linux.

Runtime 0.22.0 is built over openkal-musl `^0.31.0` and the OpenKal 0.27
implementations beneath it (Linux 0.28, macOS 0.25, Windows 0.24, FreeBSD 0.3,
UEFI 0.14, DOS 0.4, OpenSBI 0.11). OpenKal 0.27 converged its surface (one
release, one enquiry of properties, `openkal.conn`); this package names none of
the replaced operations, so the C++ runtime surface and the allocator selection
are unchanged.

## OpenKal 0.26 dependency group

Runtime 0.21.0 is built over openkal-musl `^0.30.0` and the OpenKal 0.26
implementations beneath it (Linux 0.27, macOS 0.24, Windows 0.23, FreeBSD 0.2,
UEFI 0.12, DOS 0.2, OpenSBI 0.10). The C++ runtime surface and the allocator
selection are unchanged.

## OpenKal 0.25 dependency group

Runtime 0.20.1 builds for FreeBSD above openkal-musl (`x86_64-freebsd-musl`,
`aarch64-freebsd-musl`): the selection of compiler-rt is Linux's and the ok
image's, and `clear_cache.c` is kept, since nothing beneath a program of those
rows supplies `__clear_cache`. The rows need openkal-musl 0.29.1, whose
FreeBSD port offers `elf_aux_info`, which compiler-rt's aarch64 `cpu_model`
calls there. The OpenKal conformance suite built so holds every observation in
a FreeBSD virtual machine.

Runtime 0.20.0 is built over openkal-musl `^0.29.0` and the OpenKal 0.25
implementations beneath it (Linux 0.26, macOS 0.23, Windows 0.21, OpenSBI 0.9).
The C++ runtime surface and the allocator selection are unchanged. Through the C
library, `std::filesystem::create_hard_link` gives a file a second name
(`link`, over `kal_fs_hard_link`), and a program named without a separator is
looked for by the system's conventions: on Windows PATH is split on `;` and the
`PATHEXT` suffixes are tried.

## OpenKal 0.24 dependency group

Runtime 0.19.2 keeps the volume where a name is rebuilt part by part. `X:` is a
root name only with the separator after it, so `lexically_normal` appended `D:` as
an ordinary name and the root directory replaced it (`D:/a/./b` became `/a/b`), and
so did `weakly_canonical`, which ends in it, and `path("D:/a") / "/b"`. On Windows a
program over the hosted arrangement then named every file beneath no volume: a
launcher could not start its runner (mcpp-community/mcpp#889). `lexically_normal`
now begins its result with the volume and its root directory as written, and
appending a rooted name beneath a volume keeps the volume (`D:/b`), as
[fs.path.append] states it for a system with root names. Both probes state the
three results; without the change two fail on Linux and under the Windows hosted
arrangement.

Runtime 0.19.1 reads a name beneath a volume, `X:/...`, as the C library beneath
does: `X:` is the root name and `/` the root directory, so the working directory on
a system with volumes is absolute and `absolute`, `canonical` and `relative` keep
it (openkal-llvm-runtime#64). `X:` without a separator stays an ordinary name.
Both probes (`examples/cxx`, `examples/image-cxx`) state the decomposition, the
append and the working-directory results; without the change four of them fail on
Linux and the working-directory results fail on Windows. The dependency on
openkal-musl is the compatible range `^0.28.0`.

Runtime 0.19.0 selects openkal-musl 0.28.0 and its matching OpenKal 0.24
implementations. The C++ runtime surface and allocator feature selection
remain unchanged.

## A system this package does not know (0.20.4)

Three selections named the systems they applied to, so a row a platform defines for a
system this package does not know took none of them, or the wrong one: it was built with
no builtins (`undefined symbol: __divdi3`), kept the `__bf16` conversions the 486 has no
type for, and took mimalloc, which asks the implementation beneath it for more than such a
system may have. Each now names the exception and leaves the rest to the general case. The
builtins are the ELF rows' that state no selection of their own; the 486's exclusion is
every i386 row's but Linux's; mimalloc is taken on the systems it was measured on, and
musl's own allocator, which asks for blocks of memory and nothing else, everywhere else.
Every row served before selects what it selected. The conditions are the row's own words
(system, architecture, container): a dependency edge is selected before the graph is
resolved, so what the implementation provides cannot decide it.
