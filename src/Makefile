# Builds builds/ally, the native Ally compiler.
# Warnings and ignorable errors are silenced; see .cursor/rules/unsafe-c-and-warnings.mdc.
CC ?= cc
CWARN ?= -w -Wno-everything
CFLAGS ?= -std=c11 -O2 $(CWARN)
ROOT := $(abspath ..)
BUILD := $(ROOT)/builds
SOURCES := main.c lexer.c parser.c compiler.c
OBJECTS := $(SOURCES:%.c=$(BUILD)/obj/%.o)

all: $(BUILD)/ally $(BUILD)/obj/runtime.o

# the runtime every generated program links; the driver also rebuilds it on demand with the same flags
$(BUILD)/obj/runtime.o: $(ROOT)/etc/runtime.c $(ROOT)/etc/runtime.h
	@mkdir -p $(BUILD)/obj
	$(CC) -I$(ROOT)/etc -O2 $(CWARN) -c $< -o $@

$(BUILD)/ally: $(OBJECTS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

$(BUILD)/obj/compiler.o: compiler.c certified.c $(wildcard *.h)

$(BUILD)/obj/%.o: %.c $(wildcard *.h)
	@mkdir -p $(BUILD)/obj
	$(CC) $(CFLAGS) -c $< -o $@

# the prebuilt tcc that ally --tcc builds with, see ../thirdparty/tcc.sh
tcc:
	@sh ../thirdparty/tcc.sh

clean:
	rm -rf $(BUILD)/obj $(BUILD)/ally

.PHONY: all clean tcc
