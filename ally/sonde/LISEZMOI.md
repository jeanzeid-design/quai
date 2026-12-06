# Sonde manette (yuzu)

`sonde_manette.exe` : relève, dans le préfixe Proton d'un jeu, le guid SDL de la manette
et les correspondances boutons/axes, pour régler yuzu (`regler_manette_yuzu` dans quai_ally.py).

Recompiler : `zig cc -target x86_64-windows-gnu -O2 -o sonde_manette.exe sonde_manette.c`

`SDL2-2.0.14.dll` : SDL officiel (libsdl.org, licence zlib), pour les yuzu de 2021 qui
intègrent SDL dans l'exe au lieu d'un SDL2.dll à côté.
