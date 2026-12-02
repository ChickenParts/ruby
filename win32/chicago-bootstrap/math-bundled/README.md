# CRuby 4.0.10 Chicago i386 math archive

This isolated diagnostic package builds the six missing functions reported by
`pinned-link-with-math.log` from the CRuby source checkout at revision
`048aa3c`: `erf`, `erfc`, `acosh`, `asinh`, `atanh`, and `tgamma`.

## Source provenance and edits

The source files are CRuby's `src/missing/erf.c`, `src/missing/acosh.c`, and
`src/missing/tgamma.c`. Their headers document the error-function and gamma
implementations as public domain; `acosh.c` documents its implementations as a
public-domain rewrite. `erf.c` supplies both `erf` and `erfc`; `acosh.c`
supplies all three inverse hyperbolic functions.

`acosh.c` is compiled with its three `HAVE_*` macros undefined after Ruby's
headers are included, because the pinned Chicago CRT does not provide those
symbols even though the comparison MinGW config detected them. The two
convergence diagnostics in `erf.c` were removed along with `<stdio.h>` so the
math routines do not pull a non-pinned UCRT stdio binding; the iterative
routines retain their bounded loops and return their final approximation if
that bound is reached. Ruby integration continues to use its own `rb_errno_ptr`
for `atanh` and `tgamma` errno handling.

## Build and probe targets

From this directory run `ninja`. This produces:

- `build/libchicago-ruby-math386.a`: three COFF objects defining all six names.
- `build/MATH386.EXE`: typed numerical probes; expected process exit 37.
- `build/MATHEDGE.EXE`: infinities, domain/pole and errno edge probes; expected
  process exit 37.

The standalone probe objects provide a tiny local `rb_errno_ptr` only to make
the Ruby-aware errno references executable outside Ruby. Do not include that
probe helper in the Ruby link. Link the archive before pinned MSVCRT and the
Ruby runtime objects so normal archive extraction supplies the six functions.
