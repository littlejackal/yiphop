# IRIX toolchain notes

Measured on a Tezro with small probe programs. These are the facts the
C++98 conversion (M2) and the IRIX port (M7 onward) depend on.

## Machine (the Tezro these notes were measured on)

- IRIX64 6.5.30m, IP35: 4× R16000 at 700 MHz, 4 GB memory.
- Graphics: VPro V12 ("Odyssey"), 128 MB, dual channel, two 1920×1080 monitors
  (X screen `:0.0` is 3840×1088).
- Audio: Iris Audio Processor (MAD).
- MIPSpro 7.4.4m. Default ABI from `/etc/compiler.defaults`:
  `-n32 -mips4 -r10000`.
- SGUG is installed (git and GNU make come from it); IRIX's own tools come
  first in `PATH` ([BUILDING.md](BUILDING.md#irix-65)).

## Data model (n32)

| Type | Bytes |
| --- | --- |
| char, bool | 1 |
| short | 2 |
| int, long, pointer, size_t, float, enum | 4 |
| long long, double | 8 |
| long double | 16 |
| wchar_t | 4 |

- Big-endian.
- `char` is **unsigned** (as on the Tracker's ARM; macOS arm64 and x86 are signed).
  Build the desktop version with `-funsigned-char` so the two behave the same.
- `double` and `long long` are 8-byte aligned inside structs.
- `#pragma pack(1)` works (struct {char; int;} is 5 bytes).
- Integer division and `%` truncate toward zero; `>>` on negative ints is arithmetic.
- Pointers are 4 bytes, so `sizeof(strInstrument) == 372` as on the Tracker.

## C++ language and library

Compile with `CC -n32 -mips4 -LANG:std`. Link `-lm` explicitly.

Works (checked by compiling and running):

- Templates with non-type and default parameters, full and partial
  specialisation, member functions in class templates, `typename`.
- In-class `static const int` members used as array sizes.
- Virtual functions, abstract classes, `mutable`, `explicit`, namespaces,
  anonymous structs in unions.
- `<vector>`, `<string>`, `<map>`, `<list>`, `<set>`, `<deque>`, `<bitset>`,
  `<algorithm>` (`std::sort` with a function object), `<functional>`,
  `<memory>` (`std::auto_ptr`), `<limits>`, `<sstream>`, `<iostream>`,
  `<stdexcept>`, `<typeinfo>`.
- C headers `<stdint.h>`, `<inttypes.h>`, `<stdbool.h>`, `<strings.h>`;
  `int8_t`…`uint64_t` and `INT16_MAX`-style limits are defined.
- `snprintf`, `strcasecmp`, `1LL << 40`.

Missing or different:

- **No variadic macros** (`#define F(fmt, ...)` is a syntax error). Logging
  macros must become functions or fixed-arity macros.
- **No `<cstdint>`**: include `<stdint.h>`.
- **`<cmath>` / `<math.h>` need `-lm`** at link time (`floor`, `floorf`, `powf`
  and `sinf` fail to link without it; `sqrtf` is an intrinsic).
  `sqrtf`, `floorf`, `powf`, `sinf`, `fabsf`, `std::sqrt(float)` etc. work in C++.
- **C99 float functions are C-only**: `roundf`, `lrintf`, `log2f`, `exp2f`,
  `fminf`, `fmaxf`, `copysignf` link from C compiled with `cc -c99` but are not
  declared in C++. `truncf` and `isnan` work in C++. yiphop needs its own
  inline versions of the others.
- `X11/extensions/XShm.h` must be included after `X11/Xlib.h` (it uses `Bool`).
- `-fullwarn` prints a REMARK for every class whose virtual functions are all
  inline; filter REMARKs from build output.

## Compiler warnings

Compile with `-LANG:exceptions=OFF` (the code uses no exceptions; the
desktop build has `-fno-exceptions`) and `-woff 3968,3970`. With exceptions on,
every placement new warns (cc-3321), because MIPSpro does not support placement
delete. MIPSpro reports the two `-woff` warnings even for explicit casts, so
they cannot be silenced in the source:

- 3968: a 64-bit integer converted to a smaller type. Each site is a
  ratio or percentage computed in 64 bits that fits in 32, or a clamped value.
- 3970: a pointer converted to a same-sized integer: deliberate `uintptr_t`
  arithmetic (alignment, offsets, `SampleAddress32`).

Other warnings are fixed in the source. MIPSpro's `<stdint.h>` stops with an
`#error` outside C99 mode, so C++ code includes `<inttypes.h>` instead.

## Libraries present (`/usr/lib32`)

| Need | Library | Header |
| --- | --- | --- |
| Window | `libX11`, `libXext` (MIT-SHM; compiles and links) | `X11/Xlib.h`, `X11/extensions/XShm.h` |
| Images (JPEG, PNG) | `libifl` + `libiflJFIF`, `libiflPNG` | `ifl/iflFile.h` |
| Audio | `libaudio` (AL) | `dmedia/audio.h` |
| Serial MIDI | `libmd` | `dmedia/midi.h` |
| Threads | `libpthread` | `pthread.h` |
| Fast math | `libfastm` | — |

`il/ilImage.h` (the older Image Library C++ API) is not installed; use IFL.

## Speed

A 70-line test file using `<string>`, `<vector>`, `<map>` and `<algorithm>`
compiles at `-O2` in about 1.2 s.

## Working on the SGI

Building, `PATH` and getting the code are in [BUILDING.md](BUILDING.md#irix-65);
the rules for scripts and tool options in [CONTRIBUTING.md](../CONTRIBUTING.md).

- IRIX `/bin/sh` is an old Bourne shell: besides lacking `$(...)` and
  `$((...))`, with `set -u` it counts an empty `"$@"` as unset (use
  `${1+"$@"}`). `${x%%pattern}` and `read -r` work. The default login
  shell is often csh or tcsh.
- IRIX `grep` has no `-A`, `-B`, `-m` or `-o`; `awk` is `nawk`.
- Cloning over ssh needs SGUG's ssh (`GIT_SSH_COMMAND=/usr/sgug/bin/ssh`):
  IRIX's own is too old for GitHub. Cloning over https needs nothing extra.
- When driving the SGI from another machine with `rsh`: rsh does not
  return the remote exit status (append `; echo EXIT=$status`), it needs
  to connect back to the client for stderr (so it fails behind NAT), and
  long jobs should run under `nohup ... > LOG 2>&1 < /dev/null &` so a
  dropped connection doesn't kill them.
- Copying the test projects: IRIX tar needs `B` to read from a pipe, e.g.
  `tar cf - DIR | rsh HOST 'cd DEST && /usr/bin/tar xBf -'`; on a Mac set
  `COPYFILE_DISABLE=1` and `--format ustar`.
- A window shown on a remote X server (for example XQuartz on a Mac) works
  without MIT-SHM, more slowly.
