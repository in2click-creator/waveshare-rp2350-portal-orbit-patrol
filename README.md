# PORTAL: Orbit Patrol

English | [Русский](README_RU.md)

Waveshare RP2350-Touch-LCD-2.1 · 480×480 · QMI8658 · Pico SDK

Turn the display to look around. Tap anywhere to fire at the central reticle. Hold for 0.65 s to pause and recenter. Sound starts off. Easy / Normal / Hard require 1 / 2 / 3 hits. Start with three lives. Lose one per incoming ship that gets through; earn one every five kills.

## [Portal-03.uf2](firmware/Portal-03.uf2) · [SHA-256](firmware/SHA256SUMS)

Connect the data USB-C port. Hold BOOT, tap RST, release BOOT. Copy the UF2 to the RP2350 volume. This replaces the installed program. Hold still during calibration.

Version 03 tested in simulation and on the Waveshare RP2350-Touch-LCD-2.1 board.

## Build

Pico SDK 2.2.0 · Arm GNU Toolchain 13.3.Rel1 · CMake · Ninja · Python 3

~~~sh
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S . -B build -G Ninja -DPICO_NO_PICOTOOL=1
cmake --build build
python3 pack.py
~~~

[MIT](LICENSE) · [Third-party notices](THIRD_PARTY.md)










https://github.com/user-attachments/assets/ca8c99e1-af34-4279-8be6-b20b6963517d

