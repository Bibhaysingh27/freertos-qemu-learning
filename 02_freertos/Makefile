CC = arm-none-eabi-gcc

CPU = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=softfp

CFLAGS += $(CPU)
CFLAGS += -Wall -Wextra
CFLAGS += -g -O0
CFLAGS += -ffreestanding
CFLAGS += -fno-builtin

CFLAGS += -I.
CFLAGS += -I../third_party/FreeRTOS-Kernel/include
CFLAGS += -I../third_party/FreeRTOS-Kernel/portable/GCC/ARM_CM4F

CFLAGS += -ffunction-sections
CFLAGS += -fdata-sections

KERNEL_DIR = ../third_party/FreeRTOS-Kernel

SRC = \
    startup.c \
    isr_task_notification.c \
    $(KERNEL_DIR)/event_groups.c \
    $(KERNEL_DIR)/tasks.c \
    $(KERNEL_DIR)/queue.c \
    $(KERNEL_DIR)/list.c \
    $(KERNEL_DIR)/portable/GCC/ARM_CM4F/port.c \
    $(KERNEL_DIR)/portable/MemMang/heap_4.c

TARGET = firmware

LDFLAGS = $(CPU)
LDFLAGS += -Tlinker.ld
LDFLAGS += -Wl,-Map=$(TARGET).map
LDFLAGS += -Wl,--gc-sections
LDFLAGS += -nostartfiles
LDFLAGS += -Wl,-e,Reset_Handler

OBJ = $(SRC:.c=.o)

all: $(TARGET).elf

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJ)
	$(CC) $(LDFLAGS) $(OBJ) -o $@

clean:
	rm -f $(OBJ) $(TARGET).elf $(TARGET).map

.PHONY: all clean