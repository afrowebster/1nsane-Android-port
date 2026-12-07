#pragma once
/* First-start installation: copies the game data bundled in the APK to the app's storage.
 *
 * All or nothing: 'dir' gets the bundle's stamp only once every file of the bundle is in place, so an
 * installation that failed or was interrupted is taken up again on the next start (files already in
 * place are kept). With the right stamp in place nothing is read but the stamp. */
#include <stddef.h>

/* where the bundled files come from: the APK's assets, or a plain folder in the tests */
typedef struct AssetSource {
    void *(*open)(const char *name);                  /* NULL: no such file */
    size_t (*read)(void *f, void *buf, size_t n);     /* 0: end of the file */
    void (*close)(void *f);
} AssetSource;

/* the bundle: stamp.txt, manifest.txt (one relative path per line) and the files it lists.
   1: 'dir' is complete; 0: it is not, and 'why' says why in words for the player */
int install_game_data(const AssetSource *src, const char *dir, char *why, size_t why_size);
