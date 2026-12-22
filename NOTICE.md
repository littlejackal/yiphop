# Notices

yiphop is a free music tracker for SGI IRIX. It is based on the source code of
Polyend Tracker Community Edition (CE), which is distributed under the license
in `LICENSE`. That license, including its copyright notice and the conditions
in Part 2, applies to yiphop and must be kept with all copies of it.

yiphop is not made by, endorsed by or affiliated with Polyend. "Polyend" and
"Polyend Tracker" are trademarks of Polyend Sp. z o.o. yiphop uses them only to
say where its source comes from and which project files it can read and write.

## Third-party components

### Teensy Audio Library and Teensyduino core (PJRC)
* **Location**: `src/core/libs/Audio/`, `src/core/libs/ElapsedMillis/`
* **License**: MIT License; `AudioStream.{h,cpp}` add PJRC's target-device
  condition (Clause 2), which applies only to build systems that offer a list
  of target devices.
* **Copyright**: Copyright (c) 2014-2018 Paul Stoffregen, PJRC.COM, LLC;
  portions Copyright (c) 2017-2018 Marc Paquette.

### Mutable Instruments DSP (Polyverb reverb core)
* **Location**: `src/core/libs/Audio/Polyverb/`
* **License**: MIT License
* **Copyright**: Copyright 2014 Emilie Gillet (adapted for Polyverb by Wojciech Jakóbczyk).

### FTDI / Bridgetek FT81x driver code
* **Location**: `src/core/libs/FT812/`
* **License**: FTDI driver license, as stated in the file headers: may be
  distributed in any form as long as the license information is not modified.
* **Copyright**: Copyright (c) Future Technology Devices International / Bridgetek.

### Roboto Mono (UI bitmap fonts)
* **Location**: `src/core/libs/fonts/RobotoMono-*_L4.{h,cpp}`
* **License**: Apache License 2.0
* **Copyright**: Designed by Christian Robertson / Google.

### NXP MCUXpresso section macros
* **Location**: `src/core/include/cr_section_macros.h`
* **License**: BSD-3-Clause
* **Note**: In yiphop the macros expand to nothing; only the file name and
  macro names remain.
* **Copyright**: Copyright (c) Code Red Technologies Ltd. / NXP Semiconductors.
