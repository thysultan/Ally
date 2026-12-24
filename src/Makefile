# Builds builds/ally, the native Ally compiler. Stock toolchain, default warnings, no suppression flags.
CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -O2
ROOT := $(abspath ..)
BUILD := $(ROOT)/builds
SOURCES := main.c lexer.c parser.c compiler.c
OBJECTS := $(SOURCES:%.c=$(BUILD)/obj/%.o)

all: $(BUILD)/ally

$(BUILD)/ally: $(OBJECTS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

$(BUILD)/obj/%.o: %.c $(wildcard *.h)
	@mkdir -p $(BUILD)/obj
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD)/obj $(BUILD)/ally

.PHONY: all clean
