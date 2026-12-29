Portal 21 — Waveshare RP2350-Touch-LCD-2.1
Set PICO_SDK_PATH to Pico SDK 2.2.0; add GNU Arm 13.3 to PATH.
Run from the repository root:

    cmake -S . -B build21-150 -DPORTAL_MHZ=150 -G Ninja -DPICO_NO_PICOTOOL=1
    cmake --build build21-150
    python pack.py 150

Replace 150 with 200 throughout for the experimental build. No voltage adjustment.

Generated headers included. Run python fleet.py in the repository root to regenerate both meshes from the first group in fleet.json.
Graphics: drag to rotate, tap center for paint, L/R for model, OPTIONS for individual settings. Hold then release to exit.
Auto LOD simplifies distant ships during play when Detail is enabled. Pulse animates nozzle color independently of Trail. 
Planet OFF/LOW/MED/HIGH samples none, 4x2, 4x1, 2x1 respectively.
DUAL CORE splits the primary planet between CPUs.
FPS is sampled over half-second windows. DRAW and WAIT are previous frame milliseconds excluding input and simulation; WAIT measures display waits only. 
TRAIL cycles OFF/GLOW/FLAME/BOOST. PULSE controls color and length modulation. Presets do not change DUAL CORE or FPS.

ARMORY: L/R selects a style and reticle independently. Tap center to preview.
New Game starts with the selected style. Every sector advances to the next style.
Continue applies difficulty changes, keeping prior hits and at least 1 HP per ship.
Easy cancels pending attacks. Cosmetic settings are kept until reset.

Run node panels.js inside Portal21 to regenerate panels.h (optional).
Tap PORTAL five times with gaps under 750 ms. Swipe pages. Bottom left cycles
LIGHT (flight metrics), FULL (also time one in 16 frames), OFF (freeze).
RESET then SURE clears RAM stats. BACK or hold exits. Reset between settings.
Frame page P99 MS columns are P99 and P99.9 upper bins (255 means >=254 ms).
FPSX10 is aggregate throughput scaled by ten. MIXED flags changed graphics.
Core estimates: C0 excludes LCD and join waits, C1 counts planet and large ship work.
Stages overlap: PLANET and SHIPS include their respective joins; SHIPS includes trails. No hardware counters.
Scene 0 space / 1 ships / 2 main planet / 3 both. Ships are render candidates.
Worst right field: scene x100000 + ships x10000 + candidate triangles.
Heap capacity is linker space, not measured free runtime RAM. No file logging.

Portal 21 Flip: fixed sync, two 240x480 RGB565 pages. PIO holds each color for two horizontal pixels.
System clock /16 pixel clock (9.375 or 12.5 MHz). DMA switches after reading a full frame.
COPY is zero by design: the band renderer writes directly to the hidden page.
DUAL CORE splits ships taller than 58 pixels and shares planet rendering.
ARMORY and flight use the same 240 ms return animation.

Portal 21: GRAPHICS > BASIC / DETAIL (default) / ULTRA. OPTIONS > PREV / NEXT.
Custom toggles last until a preset or reboot. Hold to exit. HULL cycles MATTE /
METAL / CHROME. STABILIZE retains near-threshold hull shades. JET LIGHT lights
nearby panels. AUTO LOD has separate near/far thresholds.
WORLD: NIGHT gates DUSK . Planet effects require PLANET above OFF.
RELIEF shades the sphere. CLOUDS rotate independently. STAR COLOR includes
extra star sizes. NEBULA and METEORS are independent.
FX: DEBRIS in explosions, EMBERS behind engines, FLASH on cockpit, INERTIA
during turns, SHAKE on damage. ARMORY previews the animated cockpit.
SYSTEM: MHZ SEC = actual CPU MHz / uptime; REC TEMP C = recovery count /
approximate die temperature at page entry (uncalibrated, 3.3V assumed).
200 MHz is outside rated speed. Reflash 150 via BOOTSEL if unstable.


Portal 21 Deck / 200 MHz
GRAPHICS > OPTIONS > FX 3/3: BOSS OFF, ON after 10 kills, TEST at New Game.
One Deck hull. Tilt to aim, tap to fire, hold for pause, Continue recenters.
Easy shows volleys without damage. Normal and Hard: the third orb costs
one life if its turret survives. Hard has two HP per turret. No global cooldown.
Planet motion pauses during the fight. MAP selects a world. RINGS ON = 21
degrees, EDGE = 7 degrees. Automatic sizes are S/M/L; select XL manually.
The generated headers are packaged. From the project directory:
node deck.js > hulls.h (Deck geometry)
python planets.py (uses v18.bin from Portal 18)
python globe.py (Twin)
NumPy and Pillow required for regenerating maps only. maps.py and hulls.py
from earlier versions are obsolete and excluded.
From repository root: python host_test.py > host.c
gcc -O1 -I. host.c -lm -o host
./host
