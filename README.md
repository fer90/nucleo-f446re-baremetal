# Nucleo F446RE bare-metal

Bare-metal image for the NUCLEO-F446RE. No HAL, no Cube, no RTOS.
Register definitions live in `include/stm32f446.h`. The clock tree,
flash wait states, and interrupt model are written up in
[NUCLEO_F446_CONTEXT.md](NUCLEO_F446_CONTEXT.md).

| Doc | Use |
|-----|-----|
| **RM0390** | F446 reference manual (registers, clocks, flash, IWDG) |
| **DS10693** | F446 datasheet (electrical limits, memory sizes, AF table) |
| **UM1724** | Nucleo-64 board (ST-Link MCO, VCP, LD2, power) |

Not RM0383. That manual is the F411.

## Current status

This repo is a bare-metal STM32F446RE lab image. SYSCLK is 168 MHz from the main PLL, sourced from the 8 MHz ST-Link MCO with HSE bypass, and the same nominal tree is rebuilt from HSI if that clock never becomes ready. Flash runs at 5 wait states with the ART prefetch and both caches enabled, which is the RM0390 Table 5 choice for 168 MHz on the Nucleo's 3.3 V rail. The regulator is left at its reset Scale 1 and over-drive is off, so 168 MHz is the ceiling of this configuration. SysTick and TIM2 are independent 1 ms interrupts. Once a second the firmware compares them, and a skew past 50 ms for three samples stops the independent-watchdog kick, so the MCU resets about 4 s later at a nominal 32 kHz LSI. A clean clone builds with `make`, checks the compare logic on the host with `make test`, and programs the board with `make flash`. A load experiment that stresses one timebase against the other, and a measured (rather than calculated) watchdog window, are not done yet.

## Build from a clean clone

Host packages: `gcc-arm-none-eabi`, `make`, `openocd`. The host `gcc` is
only needed for `make test`. A serial terminal such as `picocom` is how
you talk to the firmware. The image is `-ffreestanding -nostdlib`, so
newlib is not required.

```bash
git clone https://github.com/fer90/nucleo-f446re-baremetal.git
cd nucleo-f446re-baremetal
make
make test
make flash
```

`make` prints the size of `firmware.elf` and writes `firmware.bin`.
Both are gitignored, along with `firmware.map` and the object files.

`make flash` runs OpenOCD with `interface/stlink.cfg` and
`target/stm32f4x.cfg`, programs `firmware.elf`, verifies, and resets.
The ST-Link has to be plugged in, and OpenOCD has to be allowed to open
that USB device.

The USART is 115200 8N1 on the ST-Link VCP, usually `/dev/ttyACM0`:

```bash
picocom -b 115200 /dev/ttyACM0
```

Leave picocom with Ctrl-A then Ctrl-X. `gdb-multiarch` can attach to the
same ST-Link. The Makefile has no debug target.

## Board

- Nucleo-64, ST-LINK/V2-1
- LD2 = PA5
- VCP = USART2 on PA2/PA3, alternate function 7
- HSE = 8 MHz from the ST-Link MCO, so `HSEBYP` is required. X3 is empty
- Toolchain: `arm-none-eabi-gcc`, soft-float (`-mfloat-abi=soft`)

## Clock

```
HSE bypass 8 MHz → PLL M=4 N=168 P=2 → SYSCLK 168 MHz
HSI fallback 16 MHz → PLL M=8 N=168 P=2 → the same 168 MHz
APB2 /2 = 84 MHz, APB1 /4 = 42 MHz, USART2 BRR = 365
TIM2 clock = 2 × PCLK1 = 84 MHz, PSC = 83, ARR = 999 → 1 kHz
SysTick counts HCLK, RVR = 167999 → 1 kHz
Flash: 5 wait states, prefetch, instruction cache, data cache
IWDG: PR = /64, RLR = 1999 → 4.0 s at the nominal 32 kHz LSI
```

The boot line says which PLL source came up. Detail, including the
wait-state table and the voltage assumption, is in the context file.

## Commands

| Key | Action |
|-----|--------|
| `h` | Heartbeat (both counts, and a kick if RUN) |
| `r` | Reset the SysTick and TIM2 counts |
| `s` | SAFE. Stop kicking the IWDG. Reset follows, nominally ~4 s |
| `g` | RUN. Kick again. After a fault or a frozen tick, also realign both counts |
| `t` | Print skew, streak, fault count, latch, freeze |
| `f` | Freeze or release the SysTick count. The interrupt still runs |

The boot line `rst=…` is the sticky `RCC_CSR` flags, cleared with `RMVF`
after they are read. After `s`, expect `rst=IWDG`, often together with `PIN`.

## Timebase check

SysTick counts HCLK. TIM2 counts the APB1 timer clock, which is 2×PCLK1
because the APB1 prescaler is not 1. Both are 1 kHz and are reset together.
Once a second the firmware compares them.

`|systick − tim2|` above 50 ms for 3 samples in a row latches a fault and
enters SAFE. The IWDG kick stops, so the MCU resets about 4 s later at a
nominal LSI. The periodic line shows the skew. `faults=` counts latches.
`g` clears the latch. The count itself is ordinary SRAM and disappears
on reset.

The 1 s loop advances on whichever counter is ahead, so a dead SysTick
cannot hide the fault. If both counters stop, the IWDG still resets the MCU.

`f` holds the SysTick count so the path can be seen on the UART: three
status lines with a growing skew, then `FAULT timebase … -> SAFE`, then
`rst=IWDG` on the next boot.

Agreement does not prove the PLL source is HSE. The HSI fallback still
clocks both counters from the same PLL. `make test` runs the compare
logic on the host.
