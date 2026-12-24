/* allyc driver. For now it runs the lexer and parser on one file and reports success or the
 * JavaScript-style error. Code generation and the build step come in later units. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <libgen.h>

#include "js.h"

/* read a whole file into the arena, as UTF-8 bytes */
static int read_file (const char *path, unsigned char **bytes, size_t *count) {
	FILE *file = fopen(path, "rb");
	if (!file) return 0;
	fseek(file, 0, SEEK_END);
	long size = ftell(file);
	fseek(file, 0, SEEK_SET);
	unsigned char *buffer = arena_alloc(js_arena, size > 0 ? (size_t)size : 1);
	*count = fread(buffer, 1, size > 0 ? (size_t)size : 0, file);
	fclose(file);
	*bytes = buffer;
	return 1;
}

static int exists (const char *path) {
	struct stat info;
	return stat(path, &info) == 0;
}

/* Text to a NUL-terminated UTF-8 path in the arena */
static char *path_of (Text *text) {
	unsigned char *bytes = NULL;
	size_t count = text_to_utf8(js_arena, *text, &bytes);
	char *path = arena_alloc(js_arena, count + 1);
	memcpy(path, bytes, count);
	path[count] = 0;
	return path;
}

/* The loader for imports: the JavaScript loader in tests and ally.mjs, i.e. join(base, spec) with
 * .ally appended when the spec has no file, trimmed source. */
static Loaded load_module (Text *spec, Text *from) {
	char *name = path_of(spec);
	char *base = ".";
	if (from) {
		char *from_path = path_of(from);
		char *copy = arena_alloc(js_arena, strlen(from_path) + 1);
		strcpy(copy, from_path);
		base = dirname(copy);
	}
	size_t length = strlen(base) + strlen(name) + 8;
	char *target = arena_alloc(js_arena, length);
	snprintf(target, length, "%s/%s", base, name);
	if (!exists(target) && !(strlen(target) >= 5 && strcmp(target + strlen(target) - 5, ".ally") == 0)) {
		size_t with_extension = strlen(target) + 6;
		char *extended = arena_alloc(js_arena, with_extension);
		snprintf(extended, with_extension, "%s.ally", target);
		target = extended;
	}
	if (!exists(target)) {
		char message[512];
		snprintf(message, sizeof message, "ally: missing module %s", name);
		js_throw(message);
	}
	unsigned char *bytes = NULL;
	size_t count = 0;
	if (!read_file(target, &bytes, &count)) {
		js_throw("ally: cannot read module");
	}
	Loaded loaded;
	loaded.path = text_ascii(target);
	Text raw = text_from_utf8(js_arena, bytes, count);
	Text trimmed = text_trim(raw);
	loaded.source = text_make(trimmed.units, trimmed.length);
	return loaded;
}

int main (int argc, char **argv) {
	if (argc != 2) {
		fprintf(stderr, "usage: allyc <file.ally>\n");
		return 2;
	}

	Arena arena;
	arena_init(&arena, (size_t)256 * 1024 * 1024);
	js_init(&arena);

	unsigned char *bytes = NULL;
	size_t count = 0;
	if (!read_file(argv[1], &bytes, &count)) {
		fprintf(stderr, "ally: no such file: %s\n", argv[1]);
		return 1;
	}

	/* the same settings as ally.mjs compile() */
	Text raw = text_from_utf8(js_arena, bytes, count);
	Text source = text_trim(raw);
	state_files = arr_new();
	state_count = 1024;
	state_path = text_ascii(argv[1]);
	state_loader = load_module;
	lexer_open(&source);

	parse_program(0, V_null());
	printf("parsed %s\n", argv[1]);
	return 0;
}
