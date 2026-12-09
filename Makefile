TARGET   = firmware
CC       = arm-none-eabi-gcc
AS       = arm-none-eabi-as
OBJCOPY  = arm-none-eabi-objcopy
SIZE     = arm-none-eabi-size

CFLAGS   = -mcpu=cortex-m4 -mthumb -mfloat-abi=soft \
           -O0 -g3 -Wall -Wextra -ffreestanding -nostdlib \
           -Iinclude
ASFLAGS  = -mcpu=cortex-m4 -mthumb
LDFLAGS  = -T linker.ld -nostdlib -Wl,-Map=$(TARGET).map

OBJS = src/startup.o src/main.o src/uart.o src/tick.o src/clock.o src/timer.o src/iwdg.o src/timebase.o

.PHONY: all clean flash qemu-serial test

all: $(TARGET).bin
	$(SIZE) $(TARGET).elf

$(TARGET).elf: $(OBJS) linker.ld
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

src/%.o: src/%.s
	$(AS) $(ASFLAGS) $< -o $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

flash: $(TARGET).elf
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
	  -c "program $(TARGET).elf verify reset exit"

clean:
	rm -f src/*.o $(TARGET).elf $(TARGET).bin $(TARGET).map

test:
	gcc -std=c11 -Wall -Wextra -Werror -Iinclude -o /tmp/nucleo-test-timebase test/test_timebase.c src/timebase.c
	/tmp/nucleo-test-timebase
	rm -f /tmp/nucleo-test-timebase