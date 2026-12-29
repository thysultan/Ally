# Builds ./ally, the native Ally compiler. Compiler objects and the runtime live in builds/cache.
# Warnings and ignorable errors are silenced; see .cursor/rules/unsafe-c-and-warnings.mdc.
CC ?= cc
CWARN ?= -w -Wno-everything
CFLAGS ?= -std=c11 -O3 -flto $(CWARN)
ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
SRC := $(ROOT)/src
BUILD := $(ROOT)/builds
CACHE := $(BUILD)/cache
SOURCES := main.c lexer.c parser.c compile.c compile-decimal.c compile-regex.c
OBJECTS := $(SOURCES:%.c=$(CACHE)/obj/%.o)

all: $(ROOT)/ally $(CACHE)/obj/runtime.o

# the runtime every generated program links; the driver also rebuilds it on demand with the same flags
$(CACHE)/obj/runtime.o: $(ROOT)/etc/runtime.c $(ROOT)/etc/runtime.h $(ROOT)/etc/runtime-regex.h
	@mkdir -p $(CACHE)/obj
	$(CC) -I$(ROOT)/etc -O2 $(CWARN) -c $< -o $@

$(ROOT)/ally: $(OBJECTS) $(CACHE)/obj/runtime.o
	$(CC) $(CFLAGS) -o $@ $(OBJECTS) $(CACHE)/obj/runtime.o

# compile-time DEC64 folding; includes the runtime header so a folded word matches generated code
$(CACHE)/obj/compile-decimal.o: $(SRC)/compile-decimal.c $(ROOT)/etc/runtime.h
	@mkdir -p $(CACHE)/obj
	$(CC) -I$(ROOT)/etc $(CFLAGS) -c $< -o $@

# compile-time regex pattern compiler; includes the runtime header for the bytecode opcodes
$(CACHE)/obj/compile-regex.o: $(SRC)/compile-regex.c $(ROOT)/etc/runtime.h
	@mkdir -p $(CACHE)/obj
	$(CC) -I$(ROOT)/etc $(CFLAGS) -c $< -o $@

$(CACHE)/obj/compile.o: $(SRC)/compile.c $(SRC)/compile-float.c $(wildcard $(SRC)/*.h)

$(CACHE)/obj/%.o: $(SRC)/%.c $(wildcard $(SRC)/*.h)
	@mkdir -p $(CACHE)/obj
	$(CC) $(CFLAGS) -c $< -o $@

# the prebuilt tcc that ally --tcc builds with, see thirdparty/tcc.sh
tcc:
	@sh $(ROOT)/thirdparty/tcc.sh

clean:
	rm -rf $(CACHE)/obj $(BUILD)/obj $(BUILD)/ally $(ROOT)/ally

.PHONY: all clean tcc
