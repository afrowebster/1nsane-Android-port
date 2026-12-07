/* see install.h */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "install.h"

#define CHUNK (256 * 1024)
static char buf[CHUNK], old[CHUNK];

static void mkdirs(const char *path) {
    char t[1200]; snprintf(t, sizeof t, "%s", path);
    for (char *p = t + 1; *p; p++) if (*p == '/') { *p = 0; mkdir(t, 0755); *p = '/'; }
    mkdir(t, 0755);
}
/* a small text file of the bundle, NUL-terminated (free it); NULL: missing */
static char *read_text(const AssetSource *src, const char *name) {
    void *f = src->open(name);
    if (!f) return NULL;
    size_t n = 0, cap = 4096, k;
    char *t = malloc(cap);
    while ((k = src->read(f, t + n, cap - n - 1)) > 0) { n += k; if (n + 1 == cap) t = realloc(t, cap *= 2); }
    src->close(f);
    t[n] = 0;
    return t;
}
static size_t read_full(const AssetSource *src, void *f, char *p, size_t n) {
    size_t got = 0, k;
    while (got < n && (k = src->read(f, p + got, n - got)) > 0) got += k;
    return got;
}

/* close a written tmp file, make sure it is on the disk, then move it into place */
static int finish(FILE *f, int ok, const char *tmp, const char *path) {
    int e = ok ? 0 : errno;
    if (ok && (fflush(f) || fsync(fileno(f)))) { ok = 0; e = errno; }
    if (fclose(f) && ok) { ok = 0; e = errno; }
    if (ok && rename(tmp, path)) { ok = 0; e = errno; }
    if (!ok) { unlink(tmp); errno = e; }
    return ok;
}

static int same(const AssetSource *src, const char *name, const char *path) {
    FILE *o = fopen(path, "rb");
    if (!o) return 0;
    void *f = src->open(name);
    int eq = f != NULL;
    while (eq) {
        size_t n = read_full(src, f, buf, CHUNK), m = fread(old, 1, CHUNK, o);
        if (n != m || memcmp(buf, old, n)) eq = 0;
        if (n < CHUNK) break;
    }
    if (f) src->close(f);
    fclose(o);
    return eq;
}
enum { COPY_OK, COPY_MISSING, COPY_FAILED };
static int copy(const AssetSource *src, const char *name, const char *path) {
    void *f = src->open(name);
    if (!f) return COPY_MISSING;
    char tmp[1300]; snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *o = fopen(tmp, "wb");
    if (!o) { int e = errno; src->close(f); errno = e; return COPY_FAILED; }
    int ok = 1; size_t n;
    while (ok && (n = src->read(f, buf, CHUNK)) > 0) ok = fwrite(buf, 1, n, o) == n;
    int e = errno; src->close(f); errno = e;
    return finish(o, ok, tmp, path) ? COPY_OK : COPY_FAILED;
}

int install_game_data(const AssetSource *src, const char *dir, char *why, size_t nwhy) {
    char sp[1200], have[128] = "";
    snprintf(sp, sizeof sp, "%s/stamp.txt", dir);
    char *want = read_text(src, "stamp.txt");
    FILE *f = fopen(sp, "rb");
    if (f) { have[fread(have, 1, sizeof have - 1, f)] = 0; fclose(f); }
    if (want && want[0] && !strcmp(want, have)) { free(want); return 1; }
    char *list = read_text(src, "manifest.txt");
    if (!list) { snprintf(why, nwhy, "The game data is missing from the APK."); free(want); return 0; }
    unlink(sp);
    mkdirs(dir);
    int ok = 1;
    char *save = NULL;
    for (char *name = strtok_r(list, "\r\n", &save); name && ok; name = strtok_r(NULL, "\r\n", &save)) {
        char path[1200]; snprintf(path, sizeof path, "%s/%s", dir, name);
        if (same(src, name, path)) continue;
        char *slash = strrchr(path, '/');
        *slash = 0; mkdirs(path); *slash = '/';
        int r = copy(src, name, path), e = errno;
        if (r == COPY_OK) continue;
        ok = 0;
        if (r == COPY_MISSING) snprintf(why, nwhy, "The APK is damaged: %s is missing.", name);
        else if (e == ENOSPC || e == EDQUOT)
            snprintf(why, nwhy, "There is not enough free storage for the game data. Free some space and start the game again.");
        else snprintf(why, nwhy, "The game data could not be copied (%s: %s).", name, strerror(e));
    }
    /* failing to write the stamp costs only another check on the next start */
    if (ok && want && want[0]) {
        char tmp[1300]; snprintf(tmp, sizeof tmp, "%s.tmp", sp);
        if ((f = fopen(tmp, "wb"))) finish(f, fputs(want, f) >= 0, tmp, sp);
    }
    free(list); free(want);
    return ok;
}
