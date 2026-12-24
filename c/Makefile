# Builds build/allyc, the native Ally compiler. Stock toolchain, default warnings, no suppression flags.
CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -O2
ROOT := $(abspath ..)
BUILD := $(ROOT)/build
SOURCES := main.c js.c lexer.c parser.c compiler.c text.c
OBJECTS := $(SOURCES:%.c=$(BUILD)/obj/%.o)

all: $(BUILD)/allyc

$(BUILD)/allyc: $(OBJECTS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

$(BUILD)/obj/%.o: %.c $(wildcard *.h)
	@mkdir -p $(BUILD)/obj
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD)/obj $(BUILD)/allyc

.PHONY: all clean
