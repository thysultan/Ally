/* ally: the native driver. It compiles one Ally program to C in <root>/builds/<name>.c, then builds
 * that C with cc into <root>/builds/<name>, linked with the runtime in <root>/builds/obj/runtime.o, and
 * prints the executable path. <root> is the parent of the directory holding ally.
 *
 *   ally [--emit] [--name <name>] <file.ally>
 *
 * --emit writes the generated C to stdout instead of building. The golden comparison uses it. */
/* -std=c11 hides the POSIX calls used here (realpath, readlink, posix_spawnp, getcwd) unless this is set */
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <limits.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

#include "shared.h"

extern char **environ;

/* ------------------------------------------------------------------ strings and paths */

static char *cat (const char *a, const char *b) {
	size_t la = strlen(a);
	char *out = arena_alloc(ally_arena, la + strlen(b) + 1);
	memcpy(out, a, la);
	strcpy(out + la, b);
	return out;
}

/* a Text as a NUL-terminated UTF-8 string in the arena */
static char *utf8_of (Text *text) {
	unsigned char *bytes = NULL;
	size_t count = text_to_utf8(ally_arena, *text, &bytes);
	char *out = arena_alloc(ally_arena, count + 1);
	memcpy(out, bytes, count);
	out[count] = 0;
	return out;
}

static int exists (const char *path) {
	struct stat info;
	return stat(path, &info) == 0;
}

static int is_file (const char *path) {
	struct stat info;
	return stat(path, &info) == 0 && S_ISREG(info.st_mode);
}

/* path.resolve for an absolute path: removes '.', '..', and repeated slashes */
static char *normalize (const char *path) {
	size_t length = strlen(path);
	char *copy = arena_alloc(ally_arena, length + 1);
	memcpy(copy, path, length + 1);
	char *segments[4096];
	size_t count = 0;
	for (char *token = strtok(copy, "/"); token; token = strtok(NULL, "/")) {
		if (strcmp(token, ".") == 0) continue;
		if (strcmp(token, "..") == 0) {
			if (count) count--;
			continue;
		}
		segments[count++] = token;
	}
	char *out = arena_alloc(ally_arena, length + 2);
	size_t used = 0;
	out[used++] = '/';
	for (size_t i = 0; i < count; i++) {
		size_t part = strlen(segments[i]);
		memcpy(out + used, segments[i], part);
		used += part;
		if (i + 1 < count) out[used++] = '/';
	}
	out[used] = 0;
	return out;
}

/* path.resolve(base, spec) with an absolute base */
static char *resolve_path (const char *base, const char *spec) {
	if (spec[0] == '/') return normalize(spec);
	return normalize(cat(cat(base, "/"), spec));
}

/* path.dirname for an absolute path */
static char *dirname_of (const char *path) {
	const char *slash = strrchr(path, '/');
	if (!slash || slash == path) return cat("/", "");
	size_t length = (size_t)(slash - path);
	char *out = arena_alloc(ally_arena, length + 1);
	memcpy(out, path, length);
	out[length] = 0;
	return out;
}

static char *cwd_path (void) {
	char buffer[PATH_MAX];
	if (!getcwd(buffer, sizeof buffer)) ally_fail();
	return cat(buffer, "");
}

/* the path of this executable, with symbolic links resolved */
static char *executable_path (const char *argv0) {
	char buffer[PATH_MAX];
	char resolved[PATH_MAX];
#ifdef __APPLE__
	uint32_t size = sizeof buffer;
	if (_NSGetExecutablePath(buffer, &size) == 0 && realpath(buffer, resolved)) return cat(resolved, "");
#else
	ssize_t count = readlink("/proc/self/exe", buffer, sizeof buffer - 1);
	if (count > 0) {
		buffer[count] = 0;
		if (realpath(buffer, resolved)) return cat(resolved, "");
	}
#endif
	if (realpath(argv0, resolved)) return cat(resolved, "");
	ally_fail();
	return NULL;
}

/* path.basename(file, path.extname(file)) */
static char *default_name (const char *file) {
	const char *slash = strrchr(file, '/');
	const char *base = slash ? slash + 1 : file;
	size_t length = strlen(base);
	const char *dot = strrchr(base, '.');
	/* a leading dot does not start an extension, i.e .bashrc has none */
	int named_before = 0;
	if (dot) {
		for (const char *p = base; p < dot; p++) {
			if (*p != '.') named_before = 1;
		}
	}
	if (dot && named_before) length = (size_t)(dot - base);
	char *out = arena_alloc(ally_arena, length + 1);
	memcpy(out, base, length);
	out[length] = 0;
	return out;
}

/* name.replace(/[^A-Za-z0-9_-]/g, '_') over UTF-16 code units, so each unit outside the set becomes one '_' */
static char *stem_of (const char *name) {
	Text units = text_from_utf8(ally_arena, (const unsigned char *)name, strlen(name));
	char *out = arena_alloc(ally_arena, units.length + 1);
	for (size_t i = 0; i < units.length; i++) {
		uint16_t unit = units.units[i];
		int keep = (unit >= 'A' && unit <= 'Z') || (unit >= 'a' && unit <= 'z') || (unit >= '0' && unit <= '9') || unit == '_' || unit == '-';
		out[i] = keep ? (char)unit : '_';
	}
	out[units.length] = 0;
	return out;
}

/* ------------------------------------------------------------------ files */

static int read_file (const char *path, unsigned char **bytes, size_t *count) {
	FILE *file = fopen(path, "rb");
	if (!file) return 0;
	fseek(file, 0, SEEK_END);
	long size = ftell(file);
	fseek(file, 0, SEEK_SET);
	if (size < 0) {
		fclose(file);
		return 0;
	}
	unsigned char *buffer = arena_alloc(ally_arena, size > 0 ? (size_t)size : 1);
	*count = fread(buffer, 1, (size_t)size, file);
	fclose(file);
	*bytes = buffer;
	return 1;
}

/* readFileSync(path, 'utf8').trim(). A file that cannot be read is a non-syntax error. */
static Text read_source (const char *path) {
	unsigned char *bytes = NULL;
	size_t count = 0;
	if (!is_file(path) || !read_file(path, &bytes, &count)) ally_fail();
	Text raw = text_from_utf8(ally_arena, bytes, count);
	return text_trim(raw);
}

/* the loader for imports: resolves a spec against the importing file, adding .ally when needed */
static Loaded load_module (Text *spec, Text *from) {
	char *name = utf8_of(spec);
	char *base = from ? dirname_of(utf8_of(from)) : cwd_path();
	char *target = resolve_path(base, name);
	size_t length = strlen(target);
	if (!exists(target) && !(length >= 5 && strcmp(target + length - 5, ".ally") == 0)) {
		target = cat(target, ".ally");
	}
	if (!exists(target)) ally_error(cat("ally: missing module ", name));
	Loaded loaded;
	loaded.path = text_ascii(target);
	Text trimmed = read_source(target);
	loaded.source = text_make(trimmed.units, trimmed.length);
	return loaded;
}

/* ------------------------------------------------------------------ build */

/* Runs cc with the arguments the driver uses. Returns 0 when cc exits 0. Its stderr is returned in *errors. */
static int run_cc (char *const argv[], char **errors) {
	int pipefd[2];
	if (pipe(pipefd) != 0) ally_fail();
	posix_spawn_file_actions_t actions;
	posix_spawn_file_actions_init(&actions);
	posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
	posix_spawn_file_actions_adddup2(&actions, pipefd[1], 2);
	posix_spawn_file_actions_addclose(&actions, pipefd[0]);
	pid_t pid = 0;
	int spawned = posix_spawnp(&pid, "cc", &actions, NULL, argv, environ) == 0;
	posix_spawn_file_actions_destroy(&actions);
	close(pipefd[1]);

	size_t capacity = 4096, used = 0;
	char *text = malloc(capacity);
	for (;;) {
		if (used + 1024 > capacity) {
			capacity *= 2;
			text = realloc(text, capacity);
		}
		ssize_t got = read(pipefd[0], text + used, 1024);
		if (got <= 0) break;
		used += (size_t)got;
	}
	close(pipefd[0]);
	text[used] = 0;
	*errors = text;

	if (!spawned) return 1;
	int status = 0;
	waitpid(pid, &status, 0);
	return WIFEXITED(status) && WEXITSTATUS(status) == 0 ? 0 : 1;
}

static time_t modified (const char *path) {
	struct stat info;
	return stat(path, &info) == 0 ? info.st_mtime : 0;
}

/* <root>/builds/obj/runtime.o, compiled from <root>/etc/runtime.c when missing or older than its sources.
 * Builds run in parallel, so it is compiled under a private name and renamed into place. */
static char *runtime_object (const char *root, const char *build) {
	char *etc = cat(root, "/etc");
	char *source = cat(etc, "/runtime.c");
	char *object = cat(build, "/obj/runtime.o");
	time_t built = modified(object);
	if (built > modified(source) && built > modified(cat(etc, "/runtime.h"))) return object;

	mkdir(cat(build, "/obj"), 0777);
	char pid[32];
	snprintf(pid, sizeof pid, ".%ld", (long)getpid());
	char *temporary = cat(object, pid);
	char *argv[] = {"cc", cat("-I", etc), "-O2", "-c", source, "-o", temporary, NULL};
	char *errors = NULL;
	if (run_cc(argv, &errors) != 0 || rename(temporary, object) != 0) {
		fprintf(stderr, "ally: C compilation failed for %s\n%s\n", source, errors);
		unlink(temporary);
		return NULL;
	}
	return object;
}

/* Writes <build>/<stem>.c, then cc it with the runtime into <build>/<stem>. */
static int build_program (const char *file, const char *name, const char *argv0, Text *code) {
	char *root = dirname_of(dirname_of(executable_path(argv0)));
	char *build = cat(root, "/builds");
	char *stem = stem_of(name);
	char *source = cat(build, cat("/", cat(stem, ".c")));
	char *executable = cat(build, cat("/", stem));
	char *runtime = cat("-I", cat(root, "/etc"));

	mkdir(build, 0777);
	char *object = runtime_object(root, build);
	if (!object) return 1;
	unsigned char *out = NULL;
	size_t out_count = text_to_utf8(ally_arena, *code, &out);
	FILE *written = fopen(source, "wb");
	if (!written) ally_fail();
	fwrite(out, 1, out_count, written);
	fclose(written);

	char *argv[] = {"cc", runtime, "-O2", source, object, "-lm", "-o", executable, NULL};
	char *errors = NULL;
	if (run_cc(argv, &errors) != 0) {
		fprintf(stderr, "ally: C compilation failed for %s\n%s\n", file, errors);
		return 1;
	}
	printf("%s\n", executable);
	return 0;
}

/* ------------------------------------------------------------------ main */

static void usage (void) {
	fprintf(stderr, "usage: ally [--emit] [--name <name>] <file.ally>\n");
}

int main (int argc, char **argv) {
	int emit = 0;
	const char *file = NULL;
	const char *name = NULL;
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--emit") == 0) {
			emit = 1;
		} else if (strcmp(argv[i], "--name") == 0 && i + 1 < argc) {
			name = argv[++i];
		} else if (!file) {
			file = argv[i];
		} else {
			usage();
			return 2;
		}
	}
	if (!file) {
		usage();
		return 2;
	}

	Arena arena;
	arena_init(&arena, (size_t)256 * 1024 * 1024);
	ally_init(&arena);
	ally_source_name = file;

	/* the file is resolved first, and a missing one is reported with the name as given */
	char *absolute = resolve_path(cwd_path(), file);
	if (!exists(absolute)) {
		fprintf(stderr, "ally: no such file: %s\n", file);
		return 1;
	}
	Text source = read_source(absolute);

	/* the same settings the golden corpus was generated with */
	state_files = texts_new();
	state_count = 1024;
	state_path = text_ascii(absolute);
	state_loader = load_module;
	lexer_open(&source);
	Node *program = parse_program(0, NULL);
	Text *code = compile_program(0, program, NULL, 0, 0);

	if (emit) {
		unsigned char *out = NULL;
		size_t out_count = text_to_utf8(ally_arena, *code, &out);
		fwrite(out, 1, out_count, stdout);
		return 0;
	}
	if (!name) name = default_name(file);
	return build_program(file, name, argv[0], code);
}
