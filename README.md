# Nucleo F446RE bare-metal

Folder name may still say `f411`; **silicon is STM32F446RE** (DEV_ID `0x421`).

| Doc | Use |
|-----|-----|
| **RM0390** | Reference manual (registers, clocks, IWDG, …) |
| **DS10693** | Datasheet (AF table, package, electrical) |
| **UM1724** | Nucleo-64 user manual (ST-Link MCO, VCP, LD2) |

Not RM0383 (that is F411).

## Board

- Nucleo-64, ST-LINK/V2.1, `/dev/ttyACM0`
- OpenOCD: `interface/stlink.cfg` + `target/stm32f4x.cfg`
- LD2 = PA5; VCP = USART2 PA2/PA3 **AF7**
- HSE = 8 MHz from ST-Link MCO → **HSEBYP** required
- Toolchain: `arm-none-eabi-*`, `gdb-multiarch`, picocom 115200 8N1

## Live clock

HSE bypass → PLL M=4 N=168 P=2 → SYSCLK 168 MHz  
APB2/2 = 84, APB1/4 = 42 (USART2 BRR=365)  
TIM2 clk = 2×PCLK1 = 84 (PSC=83 ARR=999 → 1 kHz)  
SysTick HCLK RVR=167999 → 1 kHz  
Flash 5 WS + ART. IWDG ≈ 4 s (PR=/64 RLR=1999, LSI).

## Commands

| Key | Action |
|-----|--------|
| `h` | Heartbeat (counts + kick if RUN) |
| `r` | Reset SysTick / TIM2 counts |
| `s` | SAFE — stop IWDG kick → reset ~4 s |
| `g` | RUN — kick on. After a timebase fault, also unfreezes SysTick and realigns both counts |
| `t` | Timebase monitor: skew, streak, fault count, latch, freeze |
| `f` | Freeze or release the SysTick count (interrupt still runs) |

Boot line `rst=…` reports sticky `RCC_CSR` flags (then cleared with RMVF). After `s`, expect `rst=IWDG` (often with `PIN`).

## Timebase check

SysTick counts HCLK. TIM2 counts the APB1 timer clock (2×PCLK1). Both are 1 kHz and are reset together. Once a second the firmware compares them.

`|systick − tim2|` above 50 ms for 3 samples in a row latches a fault and enters SAFE. The IWDG kick stops, so the MCU resets about 4 s later. The periodic line shows the skew. `faults=` counts how many times the fault latched. `g` clears the latch. The count itself stays until power loss.

The 1 s loop advances on whichever counter is ahead, so a dead SysTick cannot hide the fault. If both counters stop, the IWDG still resets the MCU.

`f` holds the SysTick count so the path can be seen on the UART: three status lines with a growing skew, then `FAULT timebase … -> SAFE`, then `rst=IWDG`.

Agreement does not prove the PLL source is HSE. The HSI fallback still clocks both counters from the same PLL. `make test` runs the compare logic on the host.

## Build / flash

```bash
make
make flash
```

No HAL / CubeMX / RTOS on this board (by design).
