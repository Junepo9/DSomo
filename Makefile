CC ?= cc
CFLAGS ?= -std=c11 -O2 -g -Wall -Wextra -Wpedantic -Werror
CPPFLAGS += -Icore
BUILD_DIR ?= build

CORE_SOURCES := \
	core/nds/nds.c \
	core/cpu/arm9.c \
	core/cpu/arm7.c \
	core/mmu/mmu.c \
	core/bus/bus.c \
	core/gpu/gpu.c \
	core/audio/audio.c \
	core/cart/cart.c \
	core/input/input.c \
	core/rtc/rtc.c \
	core/bios/bios.c \
	core/savestate/savestate.c

TEST_SOURCES := tests/core_test.c
CORE_OBJECTS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(CORE_SOURCES))
TEST_OBJECTS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(TEST_SOURCES))
TEST_BINARY := $(BUILD_DIR)/core_test
ASAN_BINARY := build-asan/core_test

.PHONY: all test test-asan clean

all: $(TEST_BINARY)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(TEST_BINARY): $(CORE_OBJECTS) $(TEST_OBJECTS)
	$(CC) $(CFLAGS) $^ -o $@

test: $(TEST_BINARY)
	./$(TEST_BINARY)

test-asan:
	@mkdir -p build-asan
	$(CC) $(CPPFLAGS) -std=c11 -O1 -g -Wall -Wextra -Wpedantic -Werror \
		-fsanitize=address,undefined -fno-omit-frame-pointer \
		$(CORE_SOURCES) $(TEST_SOURCES) -o $(ASAN_BINARY)
	ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 ./$(ASAN_BINARY)

clean:
	rm -rf build build-asan build-host
