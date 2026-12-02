# CRuby 4.0.10 for Chicago

This host-side Ninja recipe builds the 80386 Win32 interpreter, its
runtime DLL, and the selected native extensions. It uses a host Ruby,
i686-w64-mingw32 GCC and binutils, and the Chicago LLVM fork. Use a Ruby
source checkout prepared with configure and Ruby's generated C sources
and headers, as for a CRuby release distribution. Keep the generated
files consistent with this branch.

Stage the recipe from the Ruby checkout. Use absolute toolchain paths
and an out-of-tree build directory. `LIBC_HEADERS` is LLVM libc's
generated header directory for its i386 Windows build.

```sh
ruby win32/chicago-bootstrap/stage.rb "$BUILD" "$LLVM_BIN" \
  "$MINGW_SYSROOT" "$LLVM_SRC" "$LIBC_HEADERS"
```

Supply the pinned Chicago import-only archives in `$BUILD/inputs`:
`libadvapi32.a`, `libkernel32.a`, `libmsvcrt.a` and `libimagehlp.a`.
The IMAGEHLP and kernel source revisions used for the guest qualification
are recorded in `full/IMAGEHLP-REVISION` and
`full/CHICAGO-KERNEL-REVISION`.

Put the corresponding i386 LLVM bootstrap inputs in the same directory:
`libchicago-msvcrt.a`, `libllvmlibc.a`,
`libclang_rt.builtins-i386.a`, `libchicago-math386.a`,
`mingw-snprintf.obj`, `libchicago-clang-libc386.a` and
`legacy-symbols.rsp`. Use the archives from the legacy Chicago LLVM
bootstrap, which targets the original 80386 and the pinned SDK.
The other math archive and the Ruby-specific runtime objects build from
source in the graph.

Extract zlib 1.3.1 to `$BUILD/full/deps/zlib-1.3.1` and libyaml 0.2.5 to
`$BUILD/full/deps/libyaml-src/yaml-0.2.5`. Copy
`$BUILD/full/deps/zconf.h` into the extracted zlib directory.

```sh
ninja -C "$BUILD" full-package native-extension
```

Install `full/package/bin` and `full/package/LIB` as sibling directories
on the guest. Install the matching IMAGEHLP.DLL in CHICAGO/SYSTEM.
The package includes Monitor, StringIO, Digest/SHA2, zlib, Psych/libyaml,
Date, Socket for IPv4, and IO/wait. The Windows-1252 and UTF-16/32
encodings and transcoders are included.

For guest checks, run `RUBY.EXE --version`, run `full/smoke.rb` beside
`full/chiprobe.so`, and run `full/process.rb`. `full/gems.rb` checks the
offline installation of the fixture from `ninja offline-gem-fixture`, staged as `C:/SMOKE.GEM`
with library `chicago_gem_smoke`. Run `full/gem-cli.rb` with the same
fixture to exercise the offline command-line install.

For Socket, put a `127.0.0.1 localhost` entry in the guest HOSTS file
and run `full/socket-smoke.rb`. It checks IPv4 address resolution, TCP
and UDP loopback, select, and duplicated socket descriptors. HTTPS
and signed gem verification require OpenSSL. RubyGems' own DNS resolver
requires system entropy or OpenSSL.

Winsock accepts up to 64 sockets per select set. Interrupting a pending
overlapped socket operation can wait for it to complete because the
bootstrap provider exposes no cancellation API.
