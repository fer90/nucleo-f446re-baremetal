# NUCLEO-F446RE context

Week 1 snapshot of this tree. It describes the clock tree, the flash
wait-state decision, and the interrupt model as they are in the source.
Numbers below are from RM0390, DS10693, and UM1724, plus behavior already
seen on this board. Where something has not been measured, it says so.

The image is bare-metal C and a small startup file. No HAL, no Cube, no RTOS.

## Silicon and board

| Item | Value |
|------|--------|
| MCU | STM32F446RE, DEV_ID `0x421` |
| Package on this Nucleo | LQFP64 |
| Flash / SRAM | 512 KB at `0x08000000`, 128 KB at `0x20000000` |
| Board | Nucleo-64, ST-LINK/V2-1, MB1136 |
| User LED | LD2 = PA5 |
| VCP | USART2, PA2 (TX) / PA3 (RX), AF7, 115200 8N1 |
| HSE | 8 MHz ST-Link MCO into PH0/OSC_IN. X3 is not fitted |
| Power | 3.3 V from the on-board regulator when USB-powered |

Use RM0390 (F446 reference manual), DS10693 (F446 datasheet), and UM1724
(Nucleo-64). RM0383 is the F411 manual. The register map is not the same.
The folder name may still say `f411`. The silicon is an F446.

## Clock tree

Out of reset, SYSCLK is HSI at 16 MHz and `PWR_CR.VOS` reads Scale 1.
`clock_init` raises the tree before any peripheral is configured. HSI is
left running.

```
                 ST-Link MCO                 HSI RC
                 8 MHz, PH0                  16 MHz (on from reset)
                      |                           |
                 HSEBYP + HSEON               (no HSEON)
                      |                           |
                 HSERDY? ---- no ----> pll_from_hsi
                      |
                     yes
                      |
                 pll_from_hse
                      |
   HSE path:  8 MHz / M=4  = 2 MHz VCO input
   HSI path: 16 MHz / M=8  = 2 MHz VCO input
                      |
                 PLLN = 168
                      |
                 VCO = 336 MHz
                 /         \
            PLLP = 2      PLLQ = 7
                |            |
           SYSCLK 168     48 MHz (legal, unused)
                |
           AHB /1 = HCLK 168 MHz
           /                \
     APB1 /4 = 42 MHz     APB2 /2 = 84 MHz
           |
     TIM2 clock = 2 × 42 = 84 MHz     (APB prescaler is not 1)
           |
     PSC=83, ARR=999 → 1 kHz update IRQ

     SysTick counts HCLK, CLKSOURCE=1 (not HCLK/8)
     RVR = 168000000/1000 - 1 = 167999 → 1 kHz
```

Both paths are checked against DS10693 Table 43 (main PLL):

| Point | This image | Datasheet |
|-------|------------|-----------|
| PLL input | 2.00 MHz | 0.95 to 2.10 MHz |
| VCO | 336 MHz | 100 to 432 MHz |
| PLLP output | 168 MHz | up to 180 MHz |
| PLLQ output | 48 MHz | up to 75 MHz |

`PLLP` encoding `00` is divide by 2. `PLLCFGR` is written only while
`PLLON` is clear. After the write, the code waits for `PLLRDY`, stores
the request in `SW`, and waits until `SWS` reads back as the PLL.

APB ceilings from the datasheet are 45 MHz (APB1) and 90 MHz (APB2).
42 and 84 sit inside those. The prescalers are programmed before the
SYSCLK switch so the buses never briefly run at 168 MHz.

USART2 baud, oversampling 16 (the reset value of OVER8):

```
USARTDIV = 42e6 / (16 × 115200) = 22.7865
BRR      = (22 << 4) | 13 = 365
actual   = 42e6 / 365 ≈ 115069 baud, about -0.11%
```

`clock_hse_ok` is set before interrupts are enabled and is only read from
the main loop. The boot line is `clk=HSE+PLL168` or
`clk=HSI+PLL168 (HSE fail)`.

### HSE bypass, and the HSI fallback

The MCO is a clock, not a crystal. Leaving `HSEBYP` clear makes the
oscillator wait for a crystal that is not on the board, and `HSERDY`
does not set. The enable order is the one RM0390 requires:

1. Clear `HSEON` and `HSEBYP`.
2. Wait until `HSERDY` falls.
3. Set `HSEBYP`, then `HSEON`.
4. Poll `HSERDY`.

The poll is one million iterations on the 16 MHz HSI. It is not a
millisecond timeout. If it expires, HSE is turned off and the PLL is
built from HSI with `M=8` instead of `M=4`. The rest of the tree
(168 / 42 / 84, both 1 kHz timebases, `BRR=365`) stays the same on paper.

HSI is factory-trimmed to about 1% (DS10693). That is usually enough for
115200 at room temperature. It is not the same clock as the MCO, and the
two timebases still agree with each other, because both are downstream of
the same PLL. Agreement is not evidence that the source was HSE.

If the ST-Link half of the board is unpowered, the MCO stops. The same
timeout is what takes the HSI path. That case has a fallback in the
source. It has not been re-checked on an externally powered board in this
pass.

### Regulator

`clock_init` does not write `PWR_CR`. The reset value of `VOS` is Scale 1
(`0b11`, RM0390 `PWR_CR`). On this part Scale 1 allows 168 MHz with
over-drive left off, and 180 MHz only with over-drive on. This image does
not set `ODEN`. 168 MHz is the ceiling of the configuration that is
actually programmed.

While the PLL is off the hardware forces Scale 3 regardless of the `VOS`
bits. The Scale 1 setting becomes active once the PLL is on, which is
before `SW` selects it. That matches the order in `clock_init`.

## Flash wait states

Decision: `FLASH_ACR.LATENCY = 5`, with `PRFTEN`, `ICEN`, and `DCEN` set.
The code writes the register, then spins until the low nibble reads back
as 5. RM0390 section 3.4.1 requires that readback before the clock switch.

### Why 5

RM0390 Table 5, "Number of wait states according to CPU clock (HCLK)
frequency". Bounds are the manual's (the lower edge is exclusive). The
1.8–2.1 V column is specified with prefetch off.

| WS | 2.7–3.6 V | 2.4–2.7 V | 2.1–2.4 V | 1.8–2.1 V, prefetch off |
|----|-----------|-----------|-----------|-------------------------|
| 0 | ≤ 30 | ≤ 24 | ≤ 22 | ≤ 20 |
| 1 | ≤ 60 | ≤ 48 | ≤ 44 | ≤ 40 |
| 2 | ≤ 90 | ≤ 72 | ≤ 66 | ≤ 60 |
| 3 | ≤ 120 | ≤ 96 | ≤ 88 | ≤ 80 |
| 4 | ≤ 150 | ≤ 120 | ≤ 110 | ≤ 100 |
| 5 | ≤ 180 | ≤ 144 | ≤ 132 | ≤ 120 |
| 6 | — | ≤ 168 | ≤ 154 | ≤ 140 |

168 MHz is above 150, so in the 2.7–3.6 V column it needs 5 WS. That same
row extends to 180 MHz, which is why 5 is enough and 4 is not. DS10693
Table 17 says the same thing at the top of the range: at 2.7–3.6 V the
flash supports 180 MHz with 5 wait states and over-drive on.

### Voltage assumption

The Nucleo 3.3 V rail sits in the 2.7–3.6 V column. Nothing in this image
reads VDD. The assumption is USB power into the on-board 3.3 V regulator.

Consequences if that assumption is wrong:

- Below 2.7 V, 168 MHz needs more than 5 WS (6 WS at 2.4–2.7 V, from the
  table above). Five would be out of spec.
- At 1.8–2.1 V the table requires prefetch off. This image turns prefetch on.
- DS10693 Table 17 also ties the very top frequency to over-drive. That
  sentence is about the 180 MHz corner. It is not a reason to turn
  over-drive on for 168 MHz at Scale 1.

### What ART does, and what it does not

DS10693 section 3.2: the ART accelerator is an instruction prefetch queue
and a branch cache in front of the 128-bit flash. With it on, CoreMark
looks like 0-wait-state execution from flash up to 180 MHz.

A hit is served from the cache or the prefetch buffer. A miss still pays
the 5 wait states programmed in `LATENCY`. Enabling ART is not a
substitute for the table. The bits in this image:

| Bit | Role |
|-----|------|
| `LATENCY = 5` | 6 CPU cycles per flash access on a miss (5 waits + the access) |
| `PRFTEN` | Prefetch, bit 8 |
| `ICEN` | Instruction cache, bit 9 |
| `DCEN` | Data cache, bit 10 |

## Interrupt model

Three handlers run. Everything else in the table aliases
`Default_Handler`, which is a branch to itself. The vector table stops at
USART2 on purpose. Enabling a higher IRQ number without extending
`startup.s` would fetch a vector from past the table.

No code writes `AIRCR.PRIGROUP` or any priority register. Every enabled
source stays at priority 0. None of them preempts another. A handler that
runs long postpones the others. Hardware counters (`SysTick` `CVR`,
`TIM2_CNT`) keep counting during that time. The software millisecond
variables advance only in the handlers, and each source has a single
pending bit, so a handler that runs for more than two periods can drop one
tick. Nothing in the current handlers does that. Week 2 is the experiment
that will.

| Source | How it is enabled | Handler | Period | What it does |
|--------|-------------------|---------|--------|--------------|
| SysTick (exception 15) | `SYST_CSR.TICKINT`, processor clock | `SysTick_Handler` | 1 ms | Increments `system_ticks`, unless `f` has frozen the count. The IRQ still runs while frozen |
| TIM2 (IRQ 28) | `TIM2_DIER.UIE`, `NVIC_ISER0` bit 28 | `TIM2_IRQHandler` | 1 ms | Clears `UIF`, increments `tim2_ticks` |
| USART2 (IRQ 38) | `USART_CR1.RXNEIE`, `NVIC_ISER1` bit 6 | `USART2_IRQHandler` | on RX | Pushes a byte into a 16-deep ring. Drops the byte when the ring is full. An overrun with no `RXNE` is cleared by reading `DR` |

`NVIC_ISER1` bit 6 is IRQ 38 because `38 - 32 = 6`.

Fault handlers (`NMI`, `HardFault`, `MemManage`, `BusFault`, `UsageFault`)
are the same spin. `MemManage`, `BusFault`, and `UsageFault` are disabled
at reset, so those faults escalate to `HardFault`. Once the watchdog is
running, a spin in `Default_Handler` stops the kick and the chip resets.
Before `iwdg_init`, the same spin hangs. There is no fault log yet.

The USART ring is single-producer (the IRQ) and single-consumer (main).
`head` and `tail` are bytes, and a byte store on this core is a single
access. There is no critical section around them. That is deliberate and
only true while the consumer stays in thread mode.

TX is polled from the main loop. The loop runs in thread mode, so any of
the three IRQs can preempt `uart_puts`. They cannot preempt each other.

### Timebase compare

Once a second, using whichever counter is ahead, `main` samples
`systick - tim2`. The compare itself is in `src/timebase.c` and has no
register access, so `make test` runs it on the host.

| Constant | Value | Meaning |
|----------|-------|---------|
| `TIMEBASE_SKEW_LIMIT_MS` | 50 | Absolute skew at or under this is ignored |
| `TIMEBASE_FAULT_STREAK` | 3 | Consecutive over-limit samples before the fault latches |

The sample period is 1 s, so three bad samples is about three seconds of
sustained skew, not a single late ISR. On the latch, `main` enters SAFE
and stops kicking the IWDG. `faults` counts latches and survives `g`.
It does not survive a reset. There is no retained-RAM section.

`g` clears the latch. If the latch is set, or the SysTick count is frozen,
it also unfreezes and zeros both counters. Otherwise the next samples
would still be far apart and SAFE would trip again.

## Reset flags and the watchdog

`main` reads `RCC_CSR` before `clock_init` and then sets `RMVF`. The boot
line prints the flags that were set: `IWDG`, `WWDG`, `SFT`, `POR`, `PIN`,
`BOR`, `LPWR`.

IWDG, from `src/iwdg.c`:

```
start (KR=0xCCCC) → unlock (0x5555) → PR=4 (/64) → RLR=1999 → wait PVU/RVU → reload (0xAAAA)
timeout at nominal LSI = (1999+1) × 64 / 32000 = 4.0 s
```

DS10693 Table 42: LSI is 32 kHz typical, 17 kHz minimum, 47 kHz maximum
(`VDD = 3 V`, −40 to 105 °C). The same reload is about 7.5 s at 17 kHz and
about 2.7 s at 47 kHz. The "4 s" figure is that calculation. It has not
been measured with a scope or a timer in this tree. Week 3 is that
measurement.

Between `KR=0xCCCC` and the reload, the counter runs from the reset reload
`0xFFF` and the reset prescaler `/4`. At 32 kHz that window is about 0.5 s.
Init has to finish inside it. Writing `PR` or `RLR` before the watchdog is
started can leave `PVU`/`RVU` stuck. That happened on this board. The
sequence above is the fix.

The watchdog cannot be stopped without a reset. SAFE mode depends on that.
The kick happens in the 1 s loop, and also on `h` and on `g`. A stuck
`Default_Handler`, a dead main loop, or the `s` command all end in an
IWDG reset.

## Known gotchas

Already hit, and visible in the history of this repo:

- HSE without `HSEBYP` never becomes ready. The MCO is not a crystal.
- Writing the IWDG prescaler and reload before `KR=0xCCCC` can wedge
  `PVU`/`RVU`. Start, then program, then reload.
- After the SAFE command, the next boot line is often `rst=IWDG|PIN`, not
  `IWDG` alone. `PIN` is the NRST flag. Treat `IWDG` as the flag that
  matters and expect `PIN` beside it.
- The two 1 kHz counters can agree while the PLL is running from HSI.
  The boot line is the source check. The skew line is not.
- The F411 reference manual (RM0383) looks close and is the wrong book.

Limits of this tree, not yet exercised as experiments:

- The vector table ends at IRQ 38. A new peripheral IRQ needs a new slot
  in `startup.s` before the NVIC enable.
- Priorities are all 0. A long handler delays the other 1 ms tick. Week 2
  is where that gets measured.
- `f` freezes the SysTick *count*. The exception still runs.
- LSI spread means the watchdog window is only nominally 4 s.
- `faults` and the mode are ordinary SRAM. An IWDG reset clears them.
  The only record that survives today is the `RCC_CSR` print on the next boot.
- There is no Clock Security System. An HSE that dies after `HSERDY` is
  not detected. CSS is the optional week-4 item.
- The HSE-ready poll is a spin count on HSI, not a timed wait. The waits
  for `HSERDY` to fall, for `PLLRDY`, for `SWS`, for the flash latency
  readback, and for `LSIRDY` have no timeout. `iwdg_init` runs after
  `clock_init`, so a stuck poll there hangs with the watchdog still off.
- Stack grows from `0x20020000` toward `.bss` with no watermark.
- `-mfloat-abi=soft`. Turning on the FPU, or linking hard-float objects,
  is a HardFault until `CPACR` enables CP10/CP11.
- `make` does not produce a host binary. `make test` does, and it only
  covers `timebase.c`.

## Not in this tree yet

Week 2 (load one handler, watch the other timebase), week 3 (measured
IWDG window, reset-reason log that survives), and week 4 (optional CSS,
then a baseline tag) are not started. No new peripherals beyond GPIOA,
USART2, TIM2, SysTick, FLASH, RCC, and IWDG.
