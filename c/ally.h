/* Shared declarations for the native Ally compiler. The JavaScript it mirrors is in src/. */
#ifndef ALLY_H
#define ALLY_H

#include <stddef.h>
#include <stdint.h>

/* One allocation for the whole compile (KTD7). Nothing is freed until the process exits. */
typedef struct Arena {
	unsigned char *base;
	size_t used;
	size_t capacity;
} Arena;

void arena_init (Arena *arena, size_t capacity);
void *arena_alloc (Arena *arena, size_t bytes);

/* Source text as UTF-16 code units, matching JavaScript string indexing (KTD4). */
typedef struct Text {
	uint16_t *units;
	size_t length;
} Text;

/* Decodes UTF-8 bytes into a Text in the arena. Invalid bytes become U+FFFD, as Node does. */
Text text_from_utf8 (Arena *arena, const unsigned char *bytes, size_t count);
/* Removes the same characters as JavaScript String.prototype.trim. Returns a view into the input. */
Text text_trim (Text text);
/* Encodes a Text as UTF-8 into the arena. */
size_t text_to_utf8 (Arena *arena, Text text, unsigned char **out);

/* Aborts with a message. Replaced by the error handler in U6 (KTD11). */
void ally_fatal (const char *message);

#endif
