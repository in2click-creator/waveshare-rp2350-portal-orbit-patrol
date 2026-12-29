# PORTAL: Orbit Patrol · 21 Deck

[English](README.md) | Русский · [История версий 01–21](CHANGELOG.md)

Waveshare RP2350-Touch-LCD-2.1 · 480×480 · QMI8658 · Pico SDK

Наклоняй плату для обзора, касайся экрана для выстрела, удерживай для паузы. После десяти сбитых кораблей начинается облёт дредноута. Уничтожь его турели, чтобы перейти дальше.

**[Скачать Portal-21-Deck-200MHz.uf2](https://github.com/in2click-creator/waveshare-rp2350-portal-orbit-patrol/raw/refs/heads/main/firmware/Portal-21-Deck-200MHz.uf2)** · [SHA-256](firmware/SHA256SUMS) · [v03](firmware/Portal-03.uf2)

Сборка на 200 МГц использует разгон без изменения напряжения. Для штатных 150 МГц см. [сборку из исходников](BUILD.md).

Подключи плату кабелем USB-C с передачей данных. Удерживая BOOT, нажми и отпусти RST, затем отпусти BOOT. Скопируй UF2 на появившийся диск. Это заменит текущую программу. При калибровке держи плату неподвижно.

![Portal 21 Deck](Portal-21-Preview.png)

## Graphics → Options

- **FX 3/3 → BOSS**: TEST — сразу после New Game, ON — после десяти побед, OFF — без босса.
- **FX 3/3 → MAP / SIZE**: выбор мира и размера, включая ручной XL.
- **WORLD 2/3 → CLOUDS**: отключи облака на TWIN, если падает FPS.

[Сборка](BUILD.md) · [MIT](LICENSE) · [Third-party notices](THIRD_PARTY.md)

