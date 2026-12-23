INCLUDE_DIRS := libc common

CC := riscv64-unknown-elf-gcc
CFLAGS := \
	-std=c23 \
	-Wall \
	-Wextra \
	-march=rv64gc \
	-mabi=lp64d \
	-mcmodel=medany \
	-ffreestanding \
	-fno-stack-protector \
	$(foreach dir,$(INCLUDE_DIRS),-I$(dir))

MEM ?= 128M

QEMU := qemu-system-riscv64
QEMUFLAGS := -machine virt \
	-cpu rv64,sstc=true \
	-bios none \
	-smp 1 \
	-m $(MEM) \
	-nographic

ifeq ($(DEBUG),1)
CFLAGS += -g
QEMUFLAGS += -S -gdb tcp::1234
endif

BUILD := build

LDSCRIPT_SRC := linker.ld.S
LDSCRIPT := $(BUILD)/linker.ld
LDFLAGS := -nostdlib -T $(LDSCRIPT)

KERNEL := $(BUILD)/pnutos.elf
TEST_KERNEL := $(BUILD)/pnutos-test.elf

SRC_DIRS := kernel libc common

SRCS_S := $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.S))
SRCS_C := $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.c))

OBJS := $(SRCS_S:%.S=$(BUILD)/%.o) $(SRCS_C:%.c=$(BUILD)/%.o)

TEST_SRCS := $(wildcard test/*.c) $(foreach dir,$(SRC_DIRS),$(wildcard test/$(dir)/*.c))
TEST_OBJS := $(filter-out $(BUILD)/kernel/main.o,$(OBJS)) $(TEST_SRCS:%.c=$(BUILD)/%.o)

DEPS := $(sort $(OBJS:.o=.d) $(TEST_OBJS:.o=.d)) $(LDSCRIPT).d

.PHONY: all run test clean

all: $(KERNEL)

$(BUILD)/%.o: %.S
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/test/%.o: CFLAGS += -I. -Itest

$(LDSCRIPT): $(LDSCRIPT_SRC)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Ikernel -E -P -MMD -MP -MF $(LDSCRIPT).d -MT $@ $< -o $@

$(KERNEL): $(OBJS) $(LDSCRIPT)
	$(CC) $(LDFLAGS) $(OBJS) -o $@

$(TEST_KERNEL): $(TEST_OBJS) $(LDSCRIPT)
	$(CC) $(LDFLAGS) $(TEST_OBJS) -o $@

run: $(KERNEL)
	$(QEMU) $(QEMUFLAGS) -kernel $(KERNEL)

test: $(TEST_KERNEL)
	$(QEMU) $(QEMUFLAGS) -kernel $(TEST_KERNEL)

clean:
	rm -rf $(BUILD)

-include $(DEPS)
