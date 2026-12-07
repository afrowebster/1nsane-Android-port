/* Android entry: extract game data from APK assets to internal storage, then run */
#include <SDL.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include "../runtime/runtime.h"
#include "install.h"

int rt_main(const char *game_dir, const char *save_dir);

#include <dirent.h>
static void rmtree(const char *path) {
    DIR *d = opendir(path);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        char p[1100]; snprintf(p, sizeof p, "%s/%s", path, e->d_name);
        struct stat st;
        if (lstat(p, &st) == 0 && S_ISDIR(st.st_mode)) rmtree(p); else unlink(p);
    }
    closedir(d);
    rmdir(path);
}

/* the bundled game data: the APK's assets/game */
static void *asset_open(const char *name) { char p[1100]; snprintf(p, sizeof p, "game/%s", name); return SDL_RWFromFile(p, "rb"); }
static size_t asset_read(void *f, void *buf, size_t n) { return SDL_RWread((SDL_RWops *)f, buf, 1, n); }
static void asset_close(void *f) { SDL_RWclose((SDL_RWops *)f); }
static const AssetSource apk_assets = { asset_open, asset_read, asset_close };

int main(int argc, char *argv[]) {
    plat_init();
    const char *base = SDL_AndroidGetInternalStoragePath();
    char game[1024], save[1024];
    /* NB: SDL_RWFromFile("game/...") looks in <internal storage>/game/ before the APK assets, so the
       extracted copy must not live there (it would shadow the assets and never get updated) */
    char old[1024]; snprintf(old, sizeof old, "%s/game", base);
    rmtree(old);
    snprintf(game, sizeof game, "%s/gamedata", base);
    snprintf(save, sizeof save, "%s/save", base);
    mkdir(save, 0755);
    char why[512];
    if (!install_game_data(&apk_assets, game, why, sizeof why)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "1nsane", why, NULL);
        return 1;   /* the next start tries again */
    }
    return rt_main(game, save);
}
