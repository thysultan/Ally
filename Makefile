# Builds builds/ally, the native Ally compiler.
# Warnings and ignorable errors are silenced; see .cursor/rules/unsafe-c-and-warnings.mdc.
CC ?= cc
CWARN ?= -w -Wno-everything
CFLAGS ?= -std=c11 -O3 -flto $(CWARN)
ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
SRC := $(ROOT)/src
BUILD := $(ROOT)/builds
SOURCES := main.c lexer.c parser.c compile.c compile-decimal.c compile-regex.c
OBJECTS := $(SOURCES:%.c=$(BUILD)/obj/%.o)

all: $(BUILD)/ally $(BUILD)/obj/runtime.o

# the runtime every generated program links; the driver also rebuilds it on demand with the same flags
$(BUILD)/obj/runtime.o: $(ROOT)/etc/runtime.c $(ROOT)/etc/runtime.h $(ROOT)/etc/runtime-regex.h
	@mkdir -p $(BUILD)/obj
	$(CC) -I$(ROOT)/etc -O2 $(CWARN) -c $< -o $@

$(BUILD)/ally: $(OBJECTS) $(BUILD)/obj/runtime.o
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS) $(BUILD)/obj/runtime.o

# compile-time DEC64 folding; includes the runtime header so a folded word matches generated code
$(BUILD)/obj/compile-decimal.o: $(SRC)/compile-decimal.c $(ROOT)/etc/runtime.h
	@mkdir -p $(BUILD)/obj
	$(CC) -I$(ROOT)/etc $(CFLAGS) -c $< -o $@

# compile-time regex pattern compiler; includes the runtime header for the bytecode opcodes
$(BUILD)/obj/compile-regex.o: $(SRC)/compile-regex.c $(ROOT)/etc/runtime.h
	@mkdir -p $(BUILD)/obj
	$(CC) -I$(ROOT)/etc $(CFLAGS) -c $< -o $@

$(BUILD)/obj/compile.o: $(SRC)/compile.c $(SRC)/compile-float.c $(wildcard $(SRC)/*.h)

$(BUILD)/obj/%.o: $(SRC)/%.c $(wildcard $(SRC)/*.h)
	@mkdir -p $(BUILD)/obj
	$(CC) $(CFLAGS) -c $< -o $@

# the prebuilt tcc that ally --tcc builds with, see thirdparty/tcc.sh
tcc:
	@sh $(ROOT)/thirdparty/tcc.sh

clean:
	rm -rf $(BUILD)/obj $(BUILD)/ally

.PHONY: all clean tcc
