/* allyc: compiles one .ally file. Unit 2 only reads and decodes the source; the pipeline arrives in later units. */
#include <stdio.h>
#include <stdlib.h>

#include "ally.h"

static unsigned char *read_file (const char *path, size_t *count) {
	FILE *file = fopen(path, "rb");
	if (!file) return NULL;
	fseek(file, 0, SEEK_END);
	long size = ftell(file);
	fseek(file, 0, SEEK_SET);
	unsigned char *bytes = malloc(size > 0 ? (size_t)size : 1);
	if (!bytes) {
		fclose(file);
		return NULL;
	}
	*count = fread(bytes, 1, (size_t)size, file);
	fclose(file);
	return bytes;
}

int main (int argc, char **argv) {
	if (argc != 2) {
		fprintf(stderr, "usage: allyc <file.ally>\n");
		return 2;
	}
	size_t count = 0;
	unsigned char *bytes = read_file(argv[1], &count);
	if (!bytes) {
		fprintf(stderr, "ally: no such file: %s\n", argv[1]);
		return 1;
	}
	Arena arena;
	arena_init(&arena, (size_t)256 * 1024 * 1024);
	Text source = text_trim(text_from_utf8(&arena, bytes, count));
	printf("%zu\n", source.length);
	return 0;
}
