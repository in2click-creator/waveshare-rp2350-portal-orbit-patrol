# PORTAL: Orbit Patrol

[English](README.md) | Русский

Waveshare RP2350-Touch-LCD-2.1 · 480×480 · QMI8658 · Pico SDK

Поворачивай экран для обзора. Тап в любом месте — выстрел в центр прицела. Удержание 0,65 с — пауза и центровка. Звук по умолчанию выключен. Easy / Normal / Hard — 1 / 2 / 3 попадания. На старте три жизни. Пропущенный атакующий корабль отнимает одну, каждые пять сбитых дают одну.

## [Portal-03.uf2](firmware/Portal-03.uf2) · [SHA-256](firmware/SHA256SUMS)

Подключи USB-C с передачей данных. Зажми BOOT, нажми и отпусти RST, отпусти BOOT. Скопируй UF2 на диск RP2350. Прошивка заменит текущую программу. Во время калибровки держи плату неподвижно.

Версия 03 проверена в симуляции и на плате Waveshare RP2350-Touch-LCD-2.1.

## Сборка

Pico SDK 2.2.0 · Arm GNU Toolchain 13.3.Rel1 · CMake · Ninja · Python 3

~~~sh
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S . -B build -G Ninja -DPICO_NO_PICOTOOL=1
cmake --build build
python3 pack.py
~~~

[MIT](LICENSE) · [Third-party notices](THIRD_PARTY.md)
