/* Sonde manette de Quai (06/12/2026).
 * Lancée dans le préfixe Proton d'un jeu, elle charge le SDL2.dll de l'émulateur
 * (yuzu…) et écrit, pour chaque manette vue, une ligne « guid<TAB>nom » dans le
 * fichier donné en 2e argument. yuzu repère une manette par ce guid : il doit venir
 * de la même version de SDL que celle de yuzu, d'où le chargement dynamique.
 * Usage : sonde_manette.exe C:\chemin\SDL2.dll Z:\chemin\sortie.txt */
#include <windows.h>
#include <stdio.h>
typedef struct { unsigned char data[16]; } SDL_GUID;
typedef int (*f_init)(unsigned);
typedef int (*f_num)(void);
typedef SDL_GUID (*f_guid)(int);
typedef void (*f_guidstr)(SDL_GUID, char *, int);
typedef const char *(*f_nom)(int);
typedef void (*f_pump)(void);
typedef int (*f_sethint)(const char *, const char *);
typedef struct { int type; union { int button; int axis; struct { int hat; int mask; } hat; } v; } Bind;
typedef void *(*f_gcopen)(int);
typedef Bind (*f_bindb)(void *, int);
typedef Bind (*f_binda)(void *, int);
int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: sonde SDL2.dll sortie.txt\n"); return 2; }
    HMODULE m = LoadLibraryA(argv[1]);
    FILE *o = fopen(argv[2], "w");
    if (!o) return 3;
    if (!m) { fprintf(o, "ERREUR\tSDL2.dll introuvable\n"); fclose(o); return 4; }
    f_init init = (f_init)GetProcAddress(m, "SDL_Init");
    f_num num = (f_num)GetProcAddress(m, "SDL_NumJoysticks");
    f_guid guid = (f_guid)GetProcAddress(m, "SDL_JoystickGetDeviceGUID");
    f_guidstr gstr = (f_guidstr)GetProcAddress(m, "SDL_JoystickGetGUIDString");
    f_nom nom = (f_nom)GetProcAddress(m, "SDL_JoystickNameForIndex");
    f_pump pump = (f_pump)GetProcAddress(m, "SDL_PumpEvents");
    f_sethint hint = (f_sethint)GetProcAddress(m, "SDL_SetHint");
    if (!init || !num || !guid || !gstr || !nom) { fprintf(o, "ERREUR\tfonctions SDL absentes\n"); fclose(o); return 5; }
    /* mêmes réglages que yuzu avant SDL_Init */
    if (hint) { hint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1"); hint("SDL_HINT_JOYSTICK_HIDAPI_SWITCH", "0"); }
    if (init(0x00000200u | 0x00002000u | 0x00004000u) != 0) { fprintf(o, "ERREUR\tSDL_Init\n"); fclose(o); return 6; }
    for (int i = 0; i < 20 && num() == 0; i++) { if (pump) pump(); Sleep(100); }
    if (pump) pump();
    int n = num();
    for (int i = 0; i < n; i++) {
        char s[64]; gstr(guid(i), s, sizeof s);
        const char *nm = nom(i);
        fprintf(o, "%s\t%s\n", s, nm ? nm : "");
        /* Correspondances SDL (bouton/axe de manette standard → numéro brut), comme l'« Auto map » de yuzu :
           lignes « b<n>\tbutton:k | hat:h:mask | axis:a » et « a<n>\t… » */
        f_gcopen gco = (f_gcopen)GetProcAddress(m, "SDL_GameControllerOpen");
        f_bindb bb = (f_bindb)GetProcAddress(m, "SDL_GameControllerGetBindForButton");
        f_binda ba = (f_binda)GetProcAddress(m, "SDL_GameControllerGetBindForAxis");
        void *gc = gco ? gco(i) : NULL;
        if (gc && bb && ba) {
            for (int b = 0; b < 15; b++) {
                Bind x = bb(gc, b);
                if (x.type == 1) fprintf(o, "b%d\tbutton:%d\n", b, x.v.button);
                else if (x.type == 2) fprintf(o, "b%d\taxis:%d\n", b, x.v.axis);
                else if (x.type == 3) fprintf(o, "b%d\that:%d:%d\n", b, x.v.hat.hat, x.v.hat.mask);
            }
            for (int a = 0; a < 6; a++) {
                Bind x = ba(gc, a);
                if (x.type == 1) fprintf(o, "a%d\tbutton:%d\n", a, x.v.button);
                else if (x.type == 2) fprintf(o, "a%d\taxis:%d\n", a, x.v.axis);
            }
        }
    }
    if (n == 0) fprintf(o, "AUCUNE\t\n");
    fclose(o);
    return 0;
}
