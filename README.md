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
| `g` | RUN — kick on |

Boot line `rst=…` reports sticky `RCC_CSR` flags (then cleared with RMVF). After `s`, expect `rst=IWDG` (often with `PIN`).

## Build / flash

```bash
make
make flash
```

No HAL / CubeMX / RTOS on this board (by design).
