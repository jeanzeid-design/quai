/* Sonde manette SDL3 (Linux natif) de Quai, 06/12/2026 : pour Orchid et les émulateurs
 * Switch 2 natifs, qui intègrent SDL3. Charge libSDL3.so.0 du système et écrit, par manette,
 * « guid<TAB>nom » puis « mapping<TAB>chaîne SDL » (a:b0,b:b1,…) dans le fichier donné.
 * Lancer avec l'environnement de Steam (SDL_GAMECONTROLLER_IGNORE_DEVICES…) pour voir
 * les manettes comme le jeu les voit.
 * zig cc -target x86_64-linux-gnu -O2 -o sonde_sdl3 sonde_sdl3.c -ldl */
#include <dlfcn.h>
#include <stdio.h>
#include <unistd.h>
typedef struct { unsigned char data[16]; } SDL_GUID;
typedef unsigned int Uint32;
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    FILE *o = fopen(argv[1], "w"); if (!o) return 3;
    void *h = dlopen("libSDL3.so.0", RTLD_NOW);
    if (!h) { fprintf(o, "ERREUR\tlibSDL3 absente\n"); fclose(o); return 4; }
    int (*init)(Uint32) = dlsym(h, "SDL_Init");
    Uint32 *(*joys)(int *) = dlsym(h, "SDL_GetJoysticks");
    SDL_GUID (*guid)(Uint32) = dlsym(h, "SDL_GetJoystickGUIDForID");
    void (*gstr)(SDL_GUID, char *, int) = dlsym(h, "SDL_GUIDToString");
    const char *(*nom)(Uint32) = dlsym(h, "SDL_GetJoystickNameForID");
    char *(*map)(Uint32) = dlsym(h, "SDL_GetGamepadMappingForID");
    void (*pump)(void) = dlsym(h, "SDL_PumpEvents");
    if (!init || !joys || !guid || !gstr) { fprintf(o, "ERREUR\tfonctions\n"); fclose(o); return 5; }
    if (!init(0x00000200u | 0x00002000u)) { fprintf(o, "ERREUR\tSDL_Init\n"); fclose(o); return 6; }
    int n = 0; Uint32 *ids = NULL;
    for (int i = 0; i < 20; i++) { if (pump) pump(); ids = joys(&n); if (n > 0) break; usleep(100000); }
    for (int i = 0; i < n; i++) {
        char s[64]; gstr(guid(ids[i]), s, sizeof s);
        const char *nm = nom ? nom(ids[i]) : "";
        fprintf(o, "%s\t%s\n", s, nm ? nm : "");
        char *m = map ? map(ids[i]) : NULL;
        if (m) fprintf(o, "mapping\t%s\n", m);
    }
    if (n == 0) fprintf(o, "AUCUNE\t\n");
    fclose(o); return 0;
}
