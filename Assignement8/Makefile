# Makefile — TP1 FreeRTOS deux LEDs (STM32F103, Cortex-M3)
PREFIX  = arm-none-eabi-
CC      = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size

TARGET  = firmware

# --- Sources ---
SRCS  = src/main.c \
        src/app_tasks.c \
        src/trace.c \
        src/stats.c \
        src/logger.c \
        src/runtime_stats_timer.c \
        src/startup_stm32f103.c \
        src/syscalls.c \
        freertos/tasks.c \
        freertos/list.c \
        freertos/queue.c \
        freertos/timers.c \
        freertos/portable/heap_4.c \
        freertos/portable/port.c

# --- Chemins d'include ---
INCLUDES = -Iinclude -Isrc -Ifreertos/portable

# --- Options ---
CPU    = -mcpu=cortex-m3 -mthumb
CFLAGS = $(CPU) $(INCLUDES) -O2 -g3 -Wall -Wextra \
         -ffunction-sections -fdata-sections \
         --specs=nano.specs --specs=nosys.specs
LDFLAGS = $(CPU) -T stm32f103.ld -Wl,--gc-sections \
          -Wl,-Map=$(TARGET).map --specs=nano.specs --specs=nosys.specs

OBJS = $(SRCS:.c=.o)

all: $(TARGET).elf $(TARGET).bin size

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) -o $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

size: $(TARGET).elf
	$(SIZE) $(TARGET).elf

clean:
	rm -f $(OBJS) $(TARGET).elf $(TARGET).bin $(TARGET).map

.PHONY: all clean size
