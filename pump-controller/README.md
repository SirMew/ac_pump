# Pump Controller (AVR, pure C)

Firmware for an Arduino Uno (ATmega328P) that switches a pump through a MOSFET
for 5 minutes every 60 minutes, with a heartbeat LED to show the MCU is alive.
Written in plain C with `avr-gcc`, built with CMake, flashed with `avrdude`.
No Arduino framework or C++ libraries are used.

## Behaviour

| Output | Pin | Behaviour |
|---|---|---|
| Heartbeat LED | PB5 (Arduino D13, on-board) | Toggles every 500 ms |
| Pump MOSFET gate | PB1 (Arduino D9) | On for 5 min, every 60 min. Off at boot. |

The first pump run starts 60 minutes after power-up. Timing comes from Timer1
(1 ms interrupt tick), so the main loop never blocks.

## Requirements

- Linux with a USB port
- Arduino Uno (or any ATmega328P board with the Arduino bootloader)
- Tools: `avr-gcc`, `avr-libc`, `avr-binutils`, `avrdude`, `cmake` (3.18+)

Install:

```bash
# Debian / Ubuntu
sudo apt install gcc-avr binutils-avr avr-libc avrdude cmake

# Fedora
sudo dnf install avr-gcc avr-binutils avr-libc avrdude cmake

# Arch
sudo pacman -S avr-gcc avr-binutils avr-libc avrdude cmake
```

Allow access to the serial port, then log out and back in:

```bash
sudo usermod -aG dialout $USER
```

## Quick start

```bash
./build.sh            # compile -> build/pump_controller.hex
./build.sh flash      # compile and upload to the board
./build.sh clean      # delete build/
```

## Project layout

```
.
├── build.sh              build / flash / clean wrapper
├── CMakeLists.txt        MCU settings, hex generation, flash target
├── cmake/
│   └── avr-gcc.cmake     CMake toolchain file (selects avr-gcc)
└── src/
    └── main.c            firmware
```

## build.sh

```
./build.sh [build|flash|clean]     default: build
```

| Environment variable | Default | Purpose |
|---|---|---|
| `PORT` | auto (`/dev/ttyACM0`, then `/dev/ttyUSB0`) | Serial port of the board |
| `BAUD` | `115200` | Programmer baud rate. Use `57600` for old-bootloader Nano clones. |

Examples:

```bash
PORT=/dev/ttyUSB0 ./build.sh flash
BAUD=57600 PORT=/dev/ttyUSB0 ./build.sh flash
```

## Configuration

Edit the top of `CMakeLists.txt`:

| Variable | Value | Notes |
|---|---|---|
| `MCU` | `atmega328p` | Passed to `-mmcu` and `avrdude -p` |
| `F_CPU` | `16000000UL` | Must match the board's clock |
| `AVRDUDE_PROGRAMMER` | `arduino` | Use `usbasp` etc. for an ISP programmer |

Pump and heartbeat timing is set in `src/main.c`:

```c
#define HEARTBEAT_MS   500UL
#define PERIOD_MS      (60UL * 60UL * 1000UL)   /* start a run every 60 min */
#define RUN_MS         (5UL * 60UL * 1000UL)    /* each run lasts 5 min     */
```

Tip: for a bench test, set `PERIOD_MS` to 10 s and `RUN_MS` to 3 s, and
restore the real values before deployment. Keep `RUN_MS` smaller than `PERIOD_MS`.

## How it works

1. `build.sh` runs CMake with `cmake/avr-gcc.cmake`, which makes CMake
   cross-compile with `avr-gcc` instead of the host compiler.
2. `CMakeLists.txt` compiles `src/main.c` with `-mmcu=atmega328p
   -DF_CPU=16000000UL -Os` and links with `--gc-sections` to drop unused code.
3. A post-build step runs `avr-objcopy` to produce `build/pump_controller.hex`
   and prints flash/RAM usage with `avr-size`.
4. The `flash` target runs:
   `avrdude -p atmega328p -c arduino -P <port> -b <baud> -U flash:w:pump_controller.hex:i`
5. Firmware: Timer1 in CTC mode fires every 1 ms and increments a `volatile`
   tick counter. `main()` reads it inside `ATOMIC_BLOCK` (a 32-bit read is not
   atomic on AVR) and compares it with timestamps for the heartbeat and pump.

## Hardware

```
D9 --[100 R]--+--- Gate  IRLZ44N
              |        Drain  --- Pump(-)       Pump(+) --- +V supply
             [10k]     Source --- GND           1N4007 across the pump,
              |                                 stripe (cathode) to +V
             GND
```

- Use a logic-level N-MOSFET (IRLZ44N or similar) so 5 V fully turns it on.
- Join the Arduino GND and the pump supply GND.
- Fit a flyback diode across a DC pump and an inline fuse on the supply.
- This circuit is for DC pumps only, not mains AC.

## Troubleshooting

| Symptom | Fix |
|---|---|
| `Permission denied` on `/dev/ttyACM0` | Add yourself to `dialout`, then log in again |
| `not in sync: resp=0x00` | Wrong baud or board. Try `BAUD=57600`. Close any serial monitor. |
| `avr-gcc not found` | Install the packages above |
| `error: no serial port found` | Check the USB cable (some are charge-only) and run `ls /dev/tty{ACM,USB}*` |
| CMake changes have no effect | `./build.sh clean`, then build again |
| LED blinks but pump never starts | The first run is 60 min after power-up. Shorten `PERIOD_MS` to test. |

## Useful commands

```bash
avr-size --mcu=atmega328p -C build/pump_controller.elf      # memory usage
avr-objdump -d build/pump_controller.elf | less             # disassembly
avrdude -p atmega328p -c arduino -P /dev/ttyACM0 -b 115200  # test connection
```
