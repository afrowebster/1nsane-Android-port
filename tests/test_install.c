#include <errno.h>
#include <sys/resource.h>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>
#include "test.h"
#include "../platform/install.h"

/* the bundle: a few files in memory */
typedef struct { const char *name; char *data; size_t n; } F;
static F files[8]; static int nf, opened;
static F *get(const char *n) { for (int i = 0; i < nf; i++) if (files[i].name && !strcmp(files[i].name, n)) return &files[i]; return NULL; }
static void put(const char *name, const char *data, size_t n) {
    F *f = get(name); if (!f) f = &files[nf++];
    free(f->data); f->name = name; f->data = malloc(n + 1); f->n = n; memcpy(f->data, data, n);
}
#define PUTS(n, s) put(n, s, strlen(s))
typedef struct { F *f; size_t at; } H;
static void *m_open(const char *n) { F *f = get(n); opened++; if (!f) return NULL; H *h = malloc(sizeof *h); *h = (H){ f, 0 }; return h; }
static size_t m_read(void *p, void *b, size_t n) {
    H *h = p; size_t l = h->f->n - h->at; if (n > l) n = l; if (n > 70000) n = 70000;   /* short reads */
    memcpy(b, h->f->data + h->at, n); h->at += n; return n; }
static const AssetSource src = { m_open, m_read, free };

static char dir[64], why[512];
static char *path(const char *n) { static char p[200]; snprintf(p, sizeof p, "%s/%s", dir, n); return p; }
static int exists(const char *n) { return access(path(n), F_OK) == 0; }
static int intact(const char *n) {
    F *f = get(n); FILE *h = fopen(path(n), "rb"); if (!h) return 0;
    char *b = malloc(f->n + 2); size_t k = fread(b, 1, f->n + 2, h); fclose(h);
    int ok = k == f->n && !memcmp(b, f->data, k); free(b); return ok; }
static int complete(void) { return intact("Game.exe") && intact("Data/big.idf") && intact("Data/Music/a.mp2") && intact("empty") && intact("stamp.txt"); }
static int install(void) { opened = 0; why[0] = 0; return install_game_data(&src, dir, why, sizeof why); }
static void fresh(void) {
    static int n; snprintf(dir, sizeof dir, "/tmp/insane_test_%d_%d", (int)getpid(), n++);
    static char big[600000]; for (size_t i = 0; i < sizeof big; i++) big[i] = (char)(i * 7 + i / 1000);
    nf = 0; memset(files, 0, sizeof files);
    PUTS("stamp.txt", "one\n"); PUTS("manifest.txt", "Game.exe\nData/big.idf\nData/Music/a.mp2\nempty\n");
    PUTS("Game.exe", "MZ game"); put("Data/big.idf", big, sizeof big); PUTS("Data/Music/a.mp2", "music"); PUTS("empty", "");
}
static void cleanup(void) { char c[100]; snprintf(c, sizeof c, "rm -rf '%s'", dir); if (system(c)) {} for (int i = 0; i < nf; i++) free(files[i].data); }
static ino_t inode(const char *n) { struct stat st; return stat(path(n), &st) ? 0 : st.st_ino; }

int main(void) {
    fresh();   /* a first start, then a normal one */
    CHECK(install() && complete()); CHECK(install() && opened == 1, "only the stamp is read, %d opened", opened);
    /* an update that changes one file without changing its size */
    PUTS("Game.exe", "MZ gamf"); PUTS("stamp.txt", "two\n");
    ino_t big = inode("Data/big.idf");
    CHECK(install() && complete()); CHECK(inode("Data/big.idf") == big, "unchanged files are not copied again");
    cleanup();

    fresh();   /* the storage is full: files over 300000 bytes can't be written */
    signal(SIGXFSZ, SIG_IGN);
    struct rlimit o, l; getrlimit(RLIMIT_FSIZE, &o); l = o; l.rlim_cur = 300000; setrlimit(RLIMIT_FSIZE, &l);
    CHECK(!install() && why[0]); CHECK(!exists("stamp.txt") && !exists("Data/big.idf") && !exists("Data/big.idf.tmp"));
    CHECK(intact("Game.exe"), "what was copied is kept"); ino_t exe = inode("Game.exe");
    setrlimit(RLIMIT_FSIZE, &o);
    CHECK(install() && complete() && inode("Game.exe") == exe, "the next start finishes the job");
    cleanup();

    fresh();   /* a failed update must not look like the old, complete version */
    CHECK(install());
    get("Data/Music/a.mp2")->name = NULL; PUTS("stamp.txt", "two\n");
    CHECK(!install() && strstr(why, "a.mp2")); CHECK(!exists("stamp.txt"));
    cleanup();

    fresh();   /* interrupted: a truncated file and a left-over temporary one */
    mkdir(dir, 0755); mkdir(path("Data"), 0755);
    FILE *f = fopen(path("Data/big.idf"), "wb"); fwrite(get("Data/big.idf")->data, 1, 262144, f); fclose(f);
    f = fopen(path("Game.exe.tmp"), "wb"); fputs("x", f); fclose(f);
    CHECK(install() && complete() && !exists("Game.exe.tmp"));
    cleanup();

    fresh(); get("manifest.txt")->name = NULL; CHECK(!install() && why[0]); cleanup();
    return test_done("install");
}
