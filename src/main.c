/* ally: the native driver. It compiles one Ally program to C in <root>/builds/cache/<name>.c, then
 * builds that C with cc into <root>/builds/user/<name>, linked with the runtime in
 * <root>/builds/cache/obj/runtime.o, and prints the executable path. <root> is the directory holding
 * ally. --out writes the executable to the given path instead of builds/user.
 *
 *   ally [--emit] [--name <name>] [--out <path>] [-O0|-O1|-O2|-O3|-Os] [--lto] [--tcc] [--parts <n>] [--rebuild] <file.ally>
 *
 * A lone <file.ally> writes the executable beside the source with the .ally suffix dropped, then
 * runs it and exits with its status. A compile error stops before the run.
 * A large program is written as several C files, <name>.<i>.c, compiled at once and linked;
 * --parts sets how many.
 * --emit writes the generated C to stdout instead of building. The golden comparison uses it.
 * -O<level> sets the optimization level for the generated C (default -O2).
 * A cc build also links with -flto, so the program and the runtime are optimized together.
 * --lto is accepted and is already the default for a cc build.
 * --tcc builds with tcc, which compiles many times faster than cc but does not optimize; tests build
 *   with it. Without a tcc it builds with cc at -O<level>, without LTO.
 * An executable already built from the same C, command and runtime is reused; --rebuild builds it
 * again anyway. */
/* -std=c11 hides the POSIX calls used here (realpath, readlink, posix_spawnp, getcwd) unless this is set */
#define _POSIX_C_SOURCE 200809L
/* and on macOS it also hides sysconf(_SC_NPROCESSORS_ONLN) */
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#endif

#include <ctype.h>
#include <fcntl.h>
#include <limits.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

#include "shared.h"

extern char **environ;

/* ------------------------------------------------------------------ strings and paths */

/* Concatenate two C strings into a new arena string. */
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

/* Whether path exists, as a file or otherwise. */
static int exists (const char *path) {
	struct stat info;
	return stat(path, &info) == 0;
}

/* Whether path names a directory. */
static int is_dir (const char *path) {
	struct stat info;
	return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

/* Create path and every missing parent. */
static void mkdir_p (const char *path) {
	char *copy = cat(path, "");
	for (char *p = copy + (copy[0] == '/'); *p; p++) {
		if (*p != '/') continue;
		*p = 0;
		mkdir(copy, 0777);
		*p = '/';
	}
	mkdir(copy, 0777);
}

/* Whether path names a regular file. */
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

/* The current working directory as an arena string. Exits if getcwd fails. */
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

/* The source path with a trailing .ally dropped, so a lone compile can write the binary beside it. */
static char *without_ally (const char *file) {
	size_t length = strlen(file);
	if (length >= 5 && strcmp(file + length - 5, ".ally") == 0) {
		char *out = arena_alloc(ally_arena, length - 4);
		memcpy(out, file, length - 5);
		out[length - 5] = 0;
		return out;
	}
	return cat(file, "");
}

/* Runs the built program with inherited stdio and returns its exit status. A signal becomes 128 plus
 * the signal number. */
static int run_program (const char *executable) {
	char *argv[] = {(char *)executable, NULL};
	pid_t pid = 0;
	if (posix_spawn(&pid, executable, NULL, NULL, argv, environ) != 0) {
		fprintf(stderr, "ally: cannot run %s\n", executable);
		return 1;
	}
	int status = 0;
	if (waitpid(pid, &status, 0) < 0) return 1;
	if (WIFEXITED(status)) return WEXITSTATUS(status);
	if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
	return 1;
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

/* Read a whole file into the arena. Returns 0 when the file cannot be opened. */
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

/* Whether every byte is ASCII, so the lexer can scan the file without widening it to UTF-16. */
static int bytes_ascii (const unsigned char *bytes, size_t count) {
	for (size_t i = 0; i < count; i++) if (bytes[i] >= 0x80) return 0;
	return 1;
}

/* ASCII trim uses the same spaces text_trim accepts below 128. */
static Text ascii_source (unsigned char *bytes, size_t count) {
	size_t start = 0, end = count;
	while (start < end && (bytes[start] == 9 || bytes[start] == 10 || bytes[start] == 11 || bytes[start] == 12 || bytes[start] == 13 || bytes[start] == 32)) start++;
	while (end > start && (bytes[end - 1] == 9 || bytes[end - 1] == 10 || bytes[end - 1] == 11 || bytes[end - 1] == 12 || bytes[end - 1] == 13 || bytes[end - 1] == 32)) end--;
	Text text = {NULL, end - start, bytes + start};
	return text;
}

/* readFileSync(path, 'utf8').trim(). A file that cannot be read is a non-syntax error. */
static Text read_source (const char *path) {
	unsigned char *bytes = NULL;
	size_t count = 0;
	if (!is_file(path) || !read_file(path, &bytes, &count)) ally_fail();
	if (bytes_ascii(bytes, count)) return ascii_source(bytes, count);
	Text raw = text_from_utf8(ally_arena, bytes, count);
	return text_trim(raw);
}

/* Whether name is an http or https URL. */
static int name_is_url (const char *name) {
	return strncmp(name, "http://", 7) == 0 || strncmp(name, "https://", 8) == 0;
}

/* Whether path ends with .ally. */
static int path_ends_ally (const char *path) {
	size_t length = strlen(path);
	return length >= 5 && strcmp(path + length - 5, ".ally") == 0;
}

/* Load a local module from the filesystem. */
static Loaded load_file_module (const char *name, Text *from);
/* Load a module from an http(s) URL, or resolve a relative spec against a URL importer. */
static Loaded load_url_module (const char *name, Text *from);

/* the loader for imports: URL specifiers fetch, local files keep the filesystem rules */
static Loaded load_module (Text *spec, Text *from) {
	char *name = utf8_of(spec);
	char *from_name = from ? utf8_of(from) : NULL;
	int from_url = from_name && name_is_url(from_name);
	if (name_is_url(name) || from_url) return load_url_module(name, from);
	return load_file_module(name, from);
}

/* local filesystem import: resolves a spec against the importing file, adding .ally when needed */
static Loaded load_file_module (const char *name, Text *from) {
	char *base = from ? dirname_of(utf8_of(from)) : cwd_path();
	char *target = resolve_path(base, name);
	if (!exists(target) && !path_ends_ally(target)) {
		target = cat(target, ".ally");
	}
	if (!exists(target)) ally_error(cat("ally: missing module ", name));
	Loaded loaded;
	loaded.path = text_ascii(target);
	Text trimmed = read_source(target);
	loaded.source = arena_alloc(ally_arena, sizeof(Text));
	*loaded.source = trimmed;
	return loaded;
}

/* ------------------------------------------------------------------ URL fetch */

#define URL_BODY_CAP 1048576

typedef struct {
	char *url;
	char *final;
	unsigned char *body;
	size_t length;
} FetchMemo;

static FetchMemo *fetch_memo = NULL;
static size_t fetch_memo_count = 0;
static size_t fetch_memo_cap = 0;

/* Lowercase ASCII letters in place. */
static void ascii_lower (char *text) {
	for (; *text; text++) *text = (char)tolower((unsigned char)*text);
}

/* Canonical http(s) URL: strip fragment, lowercase scheme and host, drop default ports. Rejects userinfo. */
static char *url_canonical (const char *input, int *https_out) {
	const char *sep = strstr(input, "://");
	if (!sep) return NULL;
	size_t scheme_len = (size_t)(sep - input);
	if (scheme_len != 4 && scheme_len != 5) return NULL;
	char scheme[6];
	if (scheme_len >= sizeof scheme) return NULL;
	memcpy(scheme, input, scheme_len);
	scheme[scheme_len] = 0;
	ascii_lower(scheme);
	int https = strcmp(scheme, "https") == 0;
	if (!https && strcmp(scheme, "http") != 0) return NULL;

	const char *rest = sep + 3;
	const char *frag = strchr(rest, '#');
	size_t rest_len = frag ? (size_t)(frag - rest) : strlen(rest);
	const char *auth_end = rest + rest_len;
	for (const char *p = rest; p < rest + rest_len; p++) {
		if (*p == '/' || *p == '?') {
			auth_end = p;
			break;
		}
	}
	size_t auth_len = (size_t)(auth_end - rest);
	if (auth_len == 0) return NULL;
	for (size_t i = 0; i < auth_len; i++) {
		if (rest[i] == '@') return NULL;
	}

	char *auth = arena_alloc(ally_arena, auth_len + 1);
	memcpy(auth, rest, auth_len);
	auth[auth_len] = 0;

	char *host = auth;
	char *port = NULL;
	if (auth[0] == '[') {
		char *close = strchr(auth, ']');
		if (!close) return NULL;
		if (close[1] == ':') {
			port = close + 2;
			close[1] = 0;
		} else if (close[1] != 0) {
			return NULL;
		}
	} else {
		char *colon = strrchr(auth, ':');
		if (colon) {
			*colon = 0;
			port = colon + 1;
		}
	}
	if (!host[0]) return NULL;
	ascii_lower(host);
	if (port && ((https && strcmp(port, "443") == 0) || (!https && strcmp(port, "80") == 0))) port = NULL;
	if (port && !port[0]) return NULL;

	const char *tail = auth_end;
	size_t tail_len = rest_len - auth_len;
	size_t out_len = strlen(scheme) + 3 + strlen(host) + (port ? 1 + strlen(port) : 0) + tail_len + 1;
	char *out = arena_alloc(ally_arena, out_len);
	if (port) snprintf(out, out_len, "%s://%s:%s%.*s", scheme, host, port, (int)tail_len, tail);
	else snprintf(out, out_len, "%s://%s%.*s", scheme, host, (int)tail_len, tail);
	if (https_out) *https_out = https;
	return out;
}

/* Look up a previously fetched canonical URL. Returns 1 and fills the body and final URL on a hit. */
static int fetch_memo_get (const char *url, unsigned char **body, size_t *length, char **final) {
	for (size_t i = 0; i < fetch_memo_count; i++) {
		if (strcmp(fetch_memo[i].url, url) == 0) {
			*body = fetch_memo[i].body;
			*length = fetch_memo[i].length;
			if (final) *final = fetch_memo[i].final;
			return 1;
		}
	}
	return 0;
}

/* Remember a fetched body and its canonical final URL. */
static void fetch_memo_put (const char *url, const char *final, unsigned char *body, size_t length) {
	if (fetch_memo_count == fetch_memo_cap) {
		fetch_memo_cap = fetch_memo_cap ? fetch_memo_cap * 2 : 8;
		fetch_memo = realloc(fetch_memo, fetch_memo_cap * sizeof *fetch_memo);
		if (!fetch_memo) ally_fail();
	}
	fetch_memo[fetch_memo_count].url = cat("", url);
	fetch_memo[fetch_memo_count].final = cat("", final);
	fetch_memo[fetch_memo_count].body = body;
	fetch_memo[fetch_memo_count].length = length;
	fetch_memo_count++;
}

/* GET one http(s) URL with /usr/bin/curl. Returns 1 and fills body plus canonical final URL on success. */
static int fetch_url (const char *input, unsigned char **body, size_t *length, char **final_url) {
	int https = 0;
	char *url = url_canonical(input, &https);
	if (!url) return 0;
	if (fetch_memo_get(url, body, length, final_url)) {
		return 1;
	}

	char tmp[] = "/tmp/ally-url-XXXXXX";
	int fd = mkstemp(tmp);
	if (fd < 0) return 0;
	close(fd);

	int outpipe[2];
	if (pipe(outpipe) != 0) {
		unlink(tmp);
		return 0;
	}

	char *argv[] = {
		"/usr/bin/curl", "-q", "--globoff", "--silent", "--show-error", "--fail", "--location",
		"--proto", "=http,https", "--proto-redir", https ? "=https" : "=http,https",
		"--max-redirs", "10", "--connect-timeout", "10", "--max-time", "30",
		"--max-filesize", "1048576", "--disallow-username-in-url", "--tlsv1.2",
		"--output", tmp, "--write-out", "%{url_effective} %{http_code}", "--url", url, NULL
	};

	posix_spawn_file_actions_t actions;
	posix_spawn_file_actions_init(&actions);
	posix_spawn_file_actions_addopen(&actions, 0, "/dev/null", O_RDONLY, 0);
	posix_spawn_file_actions_adddup2(&actions, outpipe[1], 1);
	posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", O_WRONLY, 0);
	posix_spawn_file_actions_addclose(&actions, outpipe[0]);
	pid_t pid = 0;
	int spawned = posix_spawn(&pid, argv[0], &actions, NULL, argv, environ) == 0;
	posix_spawn_file_actions_destroy(&actions);
	close(outpipe[1]);

	char record[8192];
	size_t used = 0;
	for (;;) {
		if (used + 1 >= sizeof record) break;
		ssize_t got = read(outpipe[0], record + used, sizeof record - 1 - used);
		if (got <= 0) break;
		used += (size_t)got;
	}
	close(outpipe[0]);
	record[used] = 0;

	int status = 1;
	if (spawned) {
		int wait_status = 0;
		waitpid(pid, &wait_status, 0);
		status = WIFEXITED(wait_status) ? WEXITSTATUS(wait_status) : 1;
	}

	int ok = 0;
	if (spawned && status == 0) {
		char *space = strrchr(record, ' ');
		if (space && space[1]) {
			*space = 0;
			int code = atoi(space + 1);
			int final_https = 0;
			char *canon = url_canonical(record, &final_https);
			if (canon && code >= 200 && code <= 299) {
				if (!(https && !final_https) && read_file(tmp, body, length) && *length <= URL_BODY_CAP) {
					*final_url = canon;
					fetch_memo_put(canon, canon, *body, *length);
					if (strcmp(canon, url) != 0) fetch_memo_put(url, canon, *body, *length);
					ok = 1;
				}
			}
		}
	}
	unlink(tmp);
	return ok;
}

#define URL_MOD_CAP 32
#define URL_DEPTH_CAP 16
#define URL_BYTES_CAP (8 * 1024 * 1024)
#define URL_TIME_CAP 120.0

static char **url_seen = NULL;
static size_t url_seen_count = 0;
static size_t url_seen_cap = 0;
static size_t url_bytes = 0;
static double url_seconds = 0;

/* Monotonic clock in seconds, used to cap URL import time. */
static double now_seconds (void) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* Whether this final URL has already been counted toward the import budget. */
static int url_seen_has (const char *url) {
	for (size_t i = 0; i < url_seen_count; i++) {
		if (strcmp(url_seen[i], url) == 0) return 1;
	}
	return 0;
}

/* Count a newly imported URL module. Fails when the graph exceeds URL_MOD_CAP modules. */
static void url_budget_module (const char *url) {
	if (url_seen_has(url)) return;
	if (url_seen_count >= URL_MOD_CAP) ally_error("ally: URL import graph is too large");
	if (url_seen_count == url_seen_cap) {
		url_seen_cap = url_seen_cap ? url_seen_cap * 2 : 8;
		url_seen = realloc(url_seen, url_seen_cap * sizeof *url_seen);
		if (!url_seen) ally_fail();
	}
	url_seen[url_seen_count++] = cat("", url);
}

/* RFC 3986 remove_dot_segments for an absolute path. */
static char *url_remove_dots (const char *path) {
	size_t n = strlen(path);
	char *in = arena_alloc(ally_arena, n + 1);
	memcpy(in, path, n + 1);
	char *out = arena_alloc(ally_arena, n + 2);
	size_t used = 0;
	out[used++] = '/';
	char *save = NULL;
	for (char *seg = strtok_r(in[0] == '/' ? in + 1 : in, "/", &save); seg; seg = strtok_r(NULL, "/", &save)) {
		if (strcmp(seg, ".") == 0) continue;
		if (strcmp(seg, "..") == 0) {
			if (used > 1) {
				used--;
				while (used > 1 && out[used - 1] != '/') used--;
			}
			continue;
		}
		size_t len = strlen(seg);
		memcpy(out + used, seg, len);
		used += len;
		out[used++] = '/';
	}
	if (used > 1 && path[n - 1] != '/' && out[used - 1] == '/') used--;
	out[used] = 0;
	if (used == 0) {
		out[0] = '/';
		out[1] = 0;
	}
	return out;
}

/* scheme://host[:port] of an http(s) URL, without path or query. */
static char *url_origin (const char *base) {
	const char *sep = strstr(base, "://");
	if (!sep) return NULL;
	const char *rest = sep + 3;
	const char *slash = strchr(rest, '/');
	const char *query = strchr(rest, '?');
	const char *end = rest + strlen(rest);
	if (slash && slash < end) end = slash;
	if (query && query < end) end = query;
	size_t n = (size_t)(end - base);
	char *out = arena_alloc(ally_arena, n + 1);
	memcpy(out, base, n);
	out[n] = 0;
	return out;
}

/* Directory path of an http(s) URL, ending in a slash. Query is dropped. */
static char *url_base_path (const char *base) {
	const char *sep = strstr(base, "://");
	const char *rest = sep ? sep + 3 : base;
	const char *slash = strchr(rest, '/');
	if (!slash) return cat("/", "");
	const char *query = strchr(slash, '?');
	size_t n = query ? (size_t)(query - slash) : strlen(slash);
	char *path = arena_alloc(ally_arena, n + 1);
	memcpy(path, slash, n);
	path[n] = 0;
	char *cut = strrchr(path, '/');
	if (cut) cut[1] = 0;
	return path;
}

/* Resolve ref against an http(s) base per RFC 3986. */
static char *url_resolve (const char *base, const char *ref) {
	if (isalpha((unsigned char)ref[0])) {
		const char *p = ref + 1;
		while (*p && (isalnum((unsigned char)*p) || *p == '+' || *p == '-' || *p == '.')) p++;
		if (*p == ':') return cat("", ref);
	}
	char *canon_base = url_canonical(base, NULL);
	if (!canon_base) return NULL;
	if (ref[0] == '/' && ref[1] == '/') {
		const char *sep = strstr(canon_base, "://");
		size_t scheme = (size_t)(sep - canon_base);
		char *out = arena_alloc(ally_arena, scheme + 1 + strlen(ref) + 1);
		memcpy(out, canon_base, scheme + 1);
		strcpy(out + scheme + 1, ref);
		return out;
	}
	char *origin = url_origin(canon_base);
	if (ref[0] == '/') {
		const char *query = strchr(ref, '?');
		char *path = query ? NULL : url_remove_dots(ref);
		if (query) {
			size_t n = (size_t)(query - ref);
			char *raw = arena_alloc(ally_arena, n + 1);
			memcpy(raw, ref, n);
			raw[n] = 0;
			path = url_remove_dots(raw);
			return cat(cat(origin, path), query);
		}
		return cat(origin, path);
	}
	if (ref[0] == '?') return cat(cat(origin, url_base_path(canon_base)), ref);
	const char *query = strchr(ref, '?');
	char *rel = cat("", ref);
	char *q = NULL;
	if (query) {
		rel[(size_t)(query - ref)] = 0;
		q = cat("", query);
	}
	char *merged = cat(url_base_path(canon_base), rel);
	char *path = url_remove_dots(merged);
	char *out = cat(origin, path);
	return q ? cat(out, q) : out;
}

/* Fetch a URL, reusing the memo, and charge the time and byte budgets. */
static int fetch_url_budgeted (const char *url, unsigned char **body, size_t *length, char **final_url) {
	if (url_seconds > URL_TIME_CAP) ally_error("ally: URL import graph timed out");
	char *canon = url_canonical(url, NULL);
	if (canon && fetch_memo_get(canon, body, length, final_url)) {
		return 1;
	}
	double start = now_seconds();
	int ok = fetch_url(url, body, length, final_url);
	url_seconds += now_seconds() - start;
	if (url_seconds > URL_TIME_CAP) ally_error("ally: URL import graph timed out");
	if (ok) {
		url_bytes += *length;
		if (url_bytes > URL_BYTES_CAP) ally_error("ally: URL import graph is too large");
	}
	return ok;
}

/* Fetch a URL module. A relative spec is resolved against the importing URL. Retries with .ally. */
static Loaded load_url_module (const char *name, Text *from) {
	char *from_name = from ? utf8_of(from) : NULL;
	int from_url = from_name && name_is_url(from_name);
	if (state_url_depth + 1 > URL_DEPTH_CAP) ally_error("ally: URL import graph is too deep");

	char *target = NULL;
	if (name_is_url(name)) {
		target = url_canonical(name, NULL);
		if (!target) ally_error(cat("ally: missing module ", name));
	} else if (from_url) {
		target = url_resolve(from_name, name);
		if (!target) ally_error(cat("ally: missing module ", name));
		if (!name_is_url(target)) {
			ally_error(cat("ally: URL module cannot import ", name));
		}
		char *canon = url_canonical(target, NULL);
		if (!canon) ally_error(cat("ally: URL module cannot import ", name));
		target = canon;
	} else {
		ally_error(cat("ally: missing module ", name));
	}

	unsigned char *body = NULL;
	size_t length = 0;
	char *final_url = NULL;
	const char *query = strchr(target, '?');
	char *path = cat("", target);
	char *q = NULL;
	if (query) {
		path[(size_t)(query - target)] = 0;
		q = cat("", query);
	}
	int ok = fetch_url_budgeted(target, &body, &length, &final_url);
	if (!ok && !path_ends_ally(path)) {
		char *retry = cat(path, ".ally");
		ok = fetch_url_budgeted(q ? cat(retry, q) : retry, &body, &length, &final_url);
	}
	if (!ok) ally_error(cat("ally: missing module ", name));

	url_budget_module(final_url);
	Text trimmed;
	if (bytes_ascii(body, length)) trimmed = ascii_source(body, length);
	else trimmed = text_trim(text_from_utf8(ally_arena, body, length));
	Loaded loaded;
	loaded.path = text_ascii(final_url);
	loaded.source = arena_alloc(ally_arena, sizeof(Text));
	*loaded.source = trimmed;
	return loaded;
}

/* ------------------------------------------------------------------ build */

/* Runs the C compiler argv[0] (cc or tcc) with argv. Returns 0 when it exits 0. Its stderr is returned in *errors. */
static int run_cc (char *const argv[], char **errors) {
	int pipefd[2];
	if (pipe(pipefd) != 0) ally_fail();
	posix_spawn_file_actions_t actions;
	posix_spawn_file_actions_init(&actions);
	posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
	posix_spawn_file_actions_adddup2(&actions, pipefd[1], 2);
	posix_spawn_file_actions_addclose(&actions, pipefd[0]);
	pid_t pid = 0;
	int spawned = posix_spawnp(&pid, argv[0], &actions, NULL, argv, environ) == 0;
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

/* Runs the count cc commands in argvs at once. Returns 0 when all exit 0; otherwise prints the
 * stderr of each that failed, which goes to <log>.<i> meanwhile. */
static int run_cc_parallel (char **argvs[], size_t count, const char *log, const char *file) {
	pid_t *pids = arena_alloc(ally_arena, count * sizeof(pid_t));
	char **logs = arena_alloc(ally_arena, count * sizeof(char *));
	for (size_t i = 0; i < count; i++) {
		char suffix[32];
		snprintf(suffix, sizeof suffix, ".%zu", i);
		logs[i] = cat(log, suffix);
		posix_spawn_file_actions_t actions;
		posix_spawn_file_actions_init(&actions);
		posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
		posix_spawn_file_actions_addopen(&actions, 2, logs[i], O_WRONLY | O_CREAT | O_TRUNC, 0644);
		if (posix_spawnp(&pids[i], argvs[i][0], &actions, NULL, argvs[i], environ) != 0) pids[i] = 0;
		posix_spawn_file_actions_destroy(&actions);
	}
	int failed = 0;
	for (size_t i = 0; i < count; i++) {
		int status = 0;
		int ok = pids[i] && waitpid(pids[i], &status, 0) == pids[i] && WIFEXITED(status) && WEXITSTATUS(status) == 0;
		if (!ok) {
			unsigned char *errors = NULL;
			size_t length = 0;
			fprintf(stderr, "ally: C compilation failed for %s\n", file);
			if (read_file(logs[i], &errors, &length)) fwrite(errors, 1, length, stderr);
			failed = 1;
		}
		unlink(logs[i]);
	}
	return failed;
}

/* Modification time of path, or 0 when it cannot be stated. */
static time_t modified (const char *path) {
	struct stat info;
	return stat(path, &info) == 0 ? info.st_mtime : 0;
}

/* How the runtime is built for a program: an object for cc, an -flto object for --lto, or a shared
 * library for tcc. tcc cannot compile the runtime (it has no __int128), and on macOS it writes ELF
 * objects, so it cannot link cc's Mach-O object either, but it links a shared library. */
typedef enum { RUNTIME_OBJECT, RUNTIME_LTO, RUNTIME_SHARED } RuntimeKind;

#ifdef __APPLE__
#define SHARED_RUNTIME "libally.dylib"
#else
#define SHARED_RUNTIME "libally.so"
#endif

/* <root>/builds/cache/obj/runtime.o (or runtime.lto.o, or the shared library), compiled from
 * <root>/src/runtime.c when missing or older than runtime.c, runtime.h, or runtime-regex.h.
 * The LTO object is cc -O2 -flto; the others are cc -O2.
 * Builds run in parallel, so it is compiled under a private name and renamed into place. */
static char *runtime_object (const char *root, const char *cache, RuntimeKind kind) {
	char *src = cat(root, "/src");
	char *source = cat(src, "/runtime.c");
	const char *name = kind == RUNTIME_LTO ? "runtime.lto.o" : kind == RUNTIME_SHARED ? SHARED_RUNTIME : "runtime.o";
	char *object = cat(cache, cat("/obj/", name));
	time_t built = modified(object);
	if (built > modified(source) && built > modified(cat(src, "/runtime.h")) && built > modified(cat(src, "/runtime-regex.h"))) return object;

	mkdir_p(cat(cache, "/obj"));
	char pid[32];
	snprintf(pid, sizeof pid, ".%ld", (long)getpid());
	char *temporary = cat(object, pid);
	char *argv[20] = {"cc", cat("-I", src), "-O2", "-w", "-Wno-everything",
		source, "-o", temporary};
	size_t at = 8;
	if (kind == RUNTIME_SHARED) {
#ifdef __APPLE__
		argv[at++] = "-dynamiclib";
		argv[at++] = "-install_name";
		argv[at++] = "@rpath/" SHARED_RUNTIME;
#else
		argv[at++] = "-shared";
		argv[at++] = "-fPIC";
		argv[at++] = "-lm";
#endif
	} else {
		argv[at++] = "-c";
		if (kind == RUNTIME_LTO) argv[at++] = "-flto";
	}
	argv[at] = NULL;
	char *errors = NULL;
	if (run_cc(argv, &errors) != 0 || rename(temporary, object) != 0) {
		fprintf(stderr, "ally: C compilation failed for %s\n%s\n", source, errors);
		unlink(temporary);
		return NULL;
	}
	return object;
}

/* Write Text to path as UTF-8. Exits if the file cannot be opened. */
static void write_text (const char *path, Text *text) {
	unsigned char *out = NULL;
	size_t out_count = text_to_utf8(ally_arena, *text, &out);
	FILE *written = fopen(path, "wb");
	if (!written) ally_fail();
	fwrite(out, 1, out_count, written);
	fclose(written);
}

/* Generated C per part when a program is split: cc time grows with the code, so a part this size
 * takes long enough that compiling the parts at once beats one cc. */
#define PART_UNITS ((size_t)192 * 1024)

/* How many parts to build code in: the parts given with --parts, or one per PART_UNITS of code up to
 * one per CPU. With --lto the optimizing happens at link time, so the program stays one file. */
static size_t parts_for (Text *code, size_t parts, int lto) {
	if (parts) return parts;
	if (lto) return 1;
	long cpus = sysconf(_SC_NPROCESSORS_ONLN);
	parts = code->length / PART_UNITS + 1;
	if (cpus > 0 && parts > (size_t)cpus) parts = (size_t)cpus;
	return parts;
}

/* Builds the parts of a split program as <cache>/<stem>.<i>.c, compiled at once, then links them. */
static int build_parts (const char *file, const char *cache, const char *stem, const char *executable, const char *include, const char *level, const char *runtime, size_t parts, int report) {
	char ***argvs = arena_alloc(ally_arena, parts * sizeof(char **));
	char **objects = arena_alloc(ally_arena, parts * sizeof(char *));
	for (size_t i = 0; i < parts; i++) {
		char suffix[32];
		snprintf(suffix, sizeof suffix, ".%zu", i);
		char *base = cat(cache, cat("/", cat(stem, suffix)));
		char *source = cat(base, ".c");
		objects[i] = cat(base, ".o");
		write_text(source, compile_part(i, parts));
		char **argv = arena_alloc(ally_arena, 12 * sizeof(char *));
		argv[0] = "cc";
		argv[1] = (char *)include;
		argv[2] = (char *)level;
		argv[3] = "-w";
		argv[4] = "-Wno-everything";
		argv[5] = "-c";
		argv[6] = source;
		argv[7] = "-o";
		argv[8] = objects[i];
		argv[9] = NULL;
		argvs[i] = argv;
	}
	char *log = cat(cache, cat("/", cat(stem, ".log")));
	if (run_cc_parallel(argvs, parts, log, file) != 0) return 1;

	char **link = arena_alloc(ally_arena, (parts + 6) * sizeof(char *));
	size_t at = 0;
	link[at++] = "cc";
	for (size_t i = 0; i < parts; i++) link[at++] = objects[i];
	link[at++] = (char *)runtime;
	link[at++] = "-lm";
	link[at++] = "-o";
	link[at++] = (char *)executable;
	link[at] = NULL;
	char *errors = NULL;
	if (run_cc(link, &errors) != 0) {
		fprintf(stderr, "ally: C compilation failed for %s\n%s\n", file, errors);
		return 1;
	}
	if (report) printf("%s\n", executable);
	return 0;
}

/* tcc to build with for --tcc: $ALLY_TCC, else the bundle make tcc fetches into
 * <root>/thirdparty/tcc, else tcc on the PATH, else NULL. *bundle is set for the bundle, whose
 * runtime, headers and libraries tcc is pointed at. */
static char *find_tcc (const char *root, char **bundle) {
	*bundle = NULL;
	const char *given = getenv("ALLY_TCC");
	if (given && *given) return cat(given, "");
	char *lib = cat(root, "/thirdparty/tcc/lib");
	char *bundled = cat(root, "/thirdparty/tcc/tcc.exe");
	if (is_file(bundled) && access(bundled, X_OK) == 0) {
		*bundle = lib;
		return bundled;
	}
	const char *path = getenv("PATH");
	if (!path) return NULL;
	char *paths = cat(path, "");
	for (char *dir = strtok(paths, ":"); dir; dir = strtok(NULL, ":")) {
		char *candidate = cat(dir, "/tcc");
		if (is_file(candidate) && access(candidate, X_OK) == 0) return candidate;
	}
	return NULL;
}

/* FNV-1a over 16-bit units */
static uint64_t hash_units (uint64_t hash, const uint16_t *units, size_t count) {
	for (size_t i = 0; i < count; i++) {
		hash ^= units[i];
		hash *= 1099511628211ULL;
	}
	return hash;
}

/* FNV-1a over bytes. ASCII generated C hashes the same as its old UTF-16 units. */
static uint64_t hash_bytes (uint64_t hash, const unsigned char *bytes, size_t count) {
	for (size_t i = 0; i < count; i++) {
		hash ^= bytes[i];
		hash *= 1099511628211ULL;
	}
	return hash;
}

/* FNV-1a over the bytes of a C string, continuing hash. */
static uint64_t hash_string (uint64_t hash, const char *s) {
	for (; *s; s++) {
		hash ^= (unsigned char)*s;
		hash *= 1099511628211ULL;
	}
	return hash;
}

/* What a build of code depends on: the C, the compiler command, and the runtime and headers it
 * builds against, which the generated C names but does not contain. */
static char *build_key (Text *code, char **argv, const char *root, const char *runtime) {
	uint64_t hash = 14695981039346656037ULL;
	if (code->bytes) hash = hash_bytes(hash, code->bytes, code->length);
	else hash = hash_units(hash, code->units, code->length);
	for (size_t i = 0; argv[i]; i++) {
		hash = hash_string(hash, argv[i]);
		hash = hash_string(hash, " ");
	}
	const char *inputs[] = {runtime, cat(root, "/src/runtime.h"), cat(root, "/src/runtime-noinline.h"), cat(root, "/src/runtime-inline.h")};
	for (size_t i = 0; i < sizeof inputs / sizeof *inputs; i++) {
		char stamp[64];
		snprintf(stamp, sizeof stamp, ":%lld", (long long)modified(inputs[i]));
		hash = hash_string(hash_string(hash, inputs[i]), stamp);
	}
	char out[32];
	snprintf(out, sizeof out, "%016llx\n", (unsigned long long)hash);
	return cat(out, "");
}

/* Whether <executable> was built from the inputs whose key is in <key path> */
static int build_current (const char *executable, const char *key_path, const char *key) {
	unsigned char *saved = NULL;
	size_t length = 0;
	if (!is_file(executable) || !is_file(key_path) || !read_file(key_path, &saved, &length)) return 0;
	return length == strlen(key) && memcmp(saved, key, length) == 0;
}

/* Read the executable so its pages are in memory before the first launch. */
static void page_in_executable (const char *executable) {
	unsigned char *bytes = NULL;
	size_t length = 0;
	read_file(executable, &bytes, &length);
}

/* Write the build key beside the executable. A failed write is ignored. */
static void write_key (const char *key_path, const char *key) {
	FILE *written = fopen(key_path, "wb");
	if (!written) return;
	fputs(key, written);
	fclose(written);
}

/* Writes <cache>/<stem>.c, then compiles it with the runtime into <user>/<stem>, or into out when
 * given: with cc at the optimization level level (i.e. "-O2"), or with tcc, which does not optimize.
 * A cc build links runtime.lto.o with -flto. A large program is built in parts only when LTO is off.
 * A program whose C, command and runtime are those of the executable already there is not built again,
 * which also spares the operating system's check of a new executable on its first launch.
 * After a build or a reuse the driver reads the executable so its pages are already in memory.
 * <cache>/<stem>.key records them. */
static int build_program (const char *file, const char *name, const char *out, const char *argv0, Text *code, const char *level, int lto, size_t parts, int tcc, int rebuild, int report) {
	char *root = dirname_of(executable_path(argv0));
	char *build = cat(root, "/builds");
	char *cache = cat(build, "/cache");
	char *user = cat(build, "/user");
	char *stem = stem_of(name);
	char *source = cat(cache, cat("/", cat(stem, ".c")));
	char *executable = out ? out : cat(user, cat("/", stem));
	char *key_path = cat(cache, cat("/", cat(stem, ".key")));
	char *include = cat("-I", cat(root, "/src"));

	mkdir_p(cache);
	mkdir_p(user);
	mkdir_p(dirname_of(executable));
	char *bundle = NULL;
	char *compiler = tcc ? find_tcc(root, &bundle) : NULL;
	if (tcc && !compiler) fprintf(stderr, "ally: no tcc (make tcc fetches one), building with cc %s\n", level);
	char *object = runtime_object(root, cache, compiler ? RUNTIME_SHARED : lto ? RUNTIME_LTO : RUNTIME_OBJECT);
	if (!object) return 1;

	char *argv[24];
	size_t at = 0;
	if (compiler) {
		parts = 1;
		argv[at++] = compiler;
		if (bundle) {
			argv[at++] = cat("-B", bundle);
			argv[at++] = cat("-I", cat(bundle, "/include"));
			argv[at++] = cat("-L", bundle);
		}
		argv[at++] = include;
		argv[at++] = source;
		argv[at++] = cat("-L", cat(cache, "/obj"));
		argv[at++] = "-lally";
		argv[at++] = cat("-Wl,-rpath,", cat(cache, "/obj"));
#ifndef __APPLE__
		argv[at++] = "-lm";
#endif
		argv[at++] = "-w";
		argv[at++] = "-Wno-everything";
	} else {
		parts = parts_for(code, parts, lto);
		argv[at++] = "cc";
		argv[at++] = include;
		argv[at++] = (char *)level;
		argv[at++] = "-w";
		argv[at++] = "-Wno-everything";
		argv[at++] = source;
		argv[at++] = object;
		argv[at++] = "-lm";
		if (lto) argv[at++] = "-flto";
		if (parts > 1) {
			char count[32];
			snprintf(count, sizeof count, "--parts=%zu", parts);
			argv[at++] = cat(count, "");
		}
	}
	argv[at++] = "-o";
	argv[at++] = executable;
	argv[at] = NULL;

	char *key = build_key(code, argv, root, object);
	if (!rebuild && build_current(executable, key_path, key)) {
		page_in_executable(executable);
		if (report) printf("%s\n", executable);
		return 0;
	}
	unlink(key_path);
	if (parts > 1) {
		if (build_parts(file, cache, stem, executable, include, level, object, parts, report) != 0) return 1;
		write_key(key_path, key);
		page_in_executable(executable);
		return 0;
	}
	write_text(source, code);
	char *errors = NULL;
	if (run_cc(argv, &errors) != 0) {
		fprintf(stderr, "ally: C compilation failed for %s\n%s\n", file, errors);
		return 1;
	}
	write_key(key_path, key);
	page_in_executable(executable);
	if (report) printf("%s\n", executable);
	return 0;
}

/* ------------------------------------------------------------------ main */

/* Print the command line usage. */
static void usage (void) {
	fprintf(stderr, "usage: ally [--emit] [--name <name>] [--out <path>] [-O0|-O1|-O2|-O3|-Os] [--lto] [--tcc] [--parts <n>] [--rebuild] <file.ally>\n");
}

/* Parse flags, compile the given file, and either emit C, build the executable, or build and run it. */
int main (int argc, char **argv) {
	int emit = 0;
	int lto = 1;
	int tcc = 0;
	int rebuild = 0;
	int run = argc == 2;
	size_t parts = 0;
	const char *file = NULL;
	const char *name = NULL;
	const char *out_path = NULL;
	const char *level = "-O2";
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--emit") == 0) {
			emit = 1;
		} else if (strcmp(argv[i], "--name") == 0 && i + 1 < argc) {
			name = argv[++i];
		} else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
			out_path = argv[++i];
		} else if (strcmp(argv[i], "--lto") == 0) {
			lto = 1;
		} else if (strcmp(argv[i], "--tcc") == 0) {
			tcc = 1;
		} else if (strcmp(argv[i], "--rebuild") == 0) {
			rebuild = 1;
		} else if (strcmp(argv[i], "--parts") == 0 && i + 1 < argc && atoi(argv[i + 1]) > 0) {
			parts = (size_t)atoi(argv[++i]);
		} else if (strcmp(argv[i], "-O0") == 0 || strcmp(argv[i], "-O1") == 0 || strcmp(argv[i], "-O2") == 0 || strcmp(argv[i], "-O3") == 0 || strcmp(argv[i], "-Os") == 0) {
			level = argv[i];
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
	if (tcc) lto = 0;
	if (run) out_path = without_ally(file);
	char *output = NULL;
	if (out_path) {
		output = resolve_path(cwd_path(), out_path);
		if (is_dir(output) || (out_path[0] && out_path[strlen(out_path) - 1] == '/')) output = cat(output, cat("/", stem_of(name)));
	}
	if (run && output && strcmp(output, absolute) == 0) {
		fprintf(stderr, "ally: cannot write the executable over %s\n", file);
		return 1;
	}
	int built = build_program(file, name, output, argv[0], code, level, lto, parts, tcc, rebuild, !run);
	if (built != 0 || !run) return built;
	return run_program(output);
}
