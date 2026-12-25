# openkal-llvm-runtime

LLVM's C++ runtime --- libc++, libc++abi and libunwind, with compiler-rt's builtins --- configured
for [openkal-musl](https://github.com/openkal-org/openkal-musl) rather than for a host C library.
A C++ standard library is not portable the way a program is: it is configured for one C library,
and a build that merely finds that library's headers is not the same thing.

```toml
[dependencies]
openkal-llvm-runtime = "^0.23.0"
```

Most programs reach it through a platform rather than by name: it is the `compiler-runtime` and
`c++-abi` layers of [openkal-platform](https://github.com/openkal-org/openkal-platform).

| | |
|---|---|
| Release | 0.23.0, over openkal-musl 0.32 (the openkal 0.27 family) |
| Vendored | `libcxx`, `libcxxabi`, `libunwind` and compiler-rt's builtins, at the toolchain's own revision (`llvm/UPSTREAM-REV`); the compiler and linker are not |
| A program gets | containers and algorithms, strings, exceptions across frames with destructors run, `std::filesystem` (refusing what openkal cannot express), `import std;` |
| Several ok images in one process | a type is its name, an exception keeps the image that threw it ([changes](docs/changes.md)) |
| Not supported | the sanitizers: they depend on a host's internals |

## One source, four machines

`examples/same-source` is built from one `src/main.cpp`, unedited, for `x86_64-linux-gnu`,
`x86_64-windows-gnu`, `aarch64-macos` and `riscv64-none-elf`, and prints the same lines on each.
The last cannot pass by accident: beneath the program is firmware whose whole interface is
`ecall`. CI runs the artefacts on the real machines rather than inspecting them.

## Documentation

- [Design notes](docs/design.md): what is vendored, the one thing the configuration decides, the
  two configurations, what a program gets, the observation a build cannot make, the four targets,
  and the engine floors earlier releases needed.
- [Changes](docs/changes.md): what each release changed.

## License

The port is Apache-2.0; the vendored sources under `llvm/` are Apache-2.0 with LLVM exceptions
(`llvm/LICENSE.TXT`), with every change listed in `llvm/PATCHES.md`.
