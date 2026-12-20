# FanouAGA

Bibliothèque C (et assembleur 68000) d'accès direct au matériel de l'**Amiga 1200** et de son chipset
**AGA** : prise de contrôle de la machine, écran 256 couleurs, copper, blitter, sprites, manette CD32, son.
Elle est faite pour porter des jeux sur un A1200 de base (68EC020 à 14 MHz, 2 Mo de chip, sans fast),
et tourne donc aussi sur la THEA1200 et sous FS-UAE.

Premier jeu qui l'utilise : **Les Reliques de Ramsès II** (dépôt séparé `ReliquesRamsesAGA`).

(c) 2026 ALONSO Stéphane [Fanou] - licence MIT.

Version actuelle : **0.1.0** (étape 0, les fondations). Historique : [`CHANGELOG.md`](CHANGELOG.md).

## Le principe

Le jeu n'inclut qu'un en-tête, `fanouaga.h`, et n'écrit jamais dans les registres lui-même :

```c
#include "fanouaga.h"

int main(void)
{
    /* tout ce qui passe par le système (fichiers, mémoire, printf) : avant fa_init() */
    if (!fa_init(FA_NEED_AGA)) { fa_quit(); return 20; }
    while (!fa_key_pressed(FA_KEY_ESC)) {
        fa_wait_vbl();
        /* le jeu */
    }
    fa_quit();          /* le Workbench réapparaît intact */
    return 0;
}
```

## Les modules

| Module | Rôle | État |
|---|---|---|
| `fa_sys` | prise de contrôle, détection AGA/PAL, interruption de trame, copper, retour au système | 0.1.0 |
| `fa_mem` | mémoire chip ou quelconque, alignée sur 8 octets, libérée d'un coup | 0.1.0 |
| `fa_time` | compteur de trames, attente, position du faisceau | 0.1.0 |
| `fa_input` | clavier (interruption CIA-A), souris ; manette CD32 à l'étape 2 | 0.1.0 (partiel) |
| `fa_screen`, `fa_palette`, `fa_copper` | écran AGA 8 plans, palette 24 bits, listes copper | étape 1 |
| `fa_blit` | BOB avec masque, restauration du fond | étape 2 |
| `fa_sprite` | sprites AGA | étape 4 |
| `fa_audio` | musique MOD (ptplayer) et bruitages | étape 5 |
| `fa_file` | chargement des ressources | étape 1 |

## Prérequis (tour Linux)

Les outils installés pour Attrape-Étoiles suffisent (`installer-outils.sh`) :
vbcc dans `~/amiga/vbcc`, le NDK 3.2 dans `~/amiga/NDK3.2`, amitools (`xdftool`), FS-UAE, et `zip`.

## Compiler, tester

```bash
make            # lib/fanouaga.lib et les exemples dans build/
make run        # disquette des exemples et lancement de l'exemple 00 dans FS-UAE
make dist       # dist/FanouAGA-X.Y.Z.zip et l'ADF des exemples, pour la Release GitHub
make clean
```

Dans VS Code : Ctrl+Maj+B compile, « Exécuter la tâche de test » lance FS-UAE.

**L'exemple 00** change la couleur du fond à chaque trame et fait monter et descendre une barre dessinée par
le copper. Échap (ou le bouton gauche de la souris) rend la main : le Shell ou le Workbench doit revenir
intact, clavier compris. Sur la THEA1200 : copier `build/00_fondations/fondations` sur la clé et le lancer
depuis le Shell en profil A1200.

## Utiliser la bibliothèque dans un jeu

```make
FANOUAGA ?= ../FanouAGA
CFLAGS   += -I$(FANOUAGA)/include
# à l'édition de liens : ajouter $(FANOUAGA)/lib/fanouaga.lib
```

## Arborescence

```
FanouAGA/
├── include/      fanouaga.h et un en-tête par module (documentation des fonctions)
├── src/          modules en C
├── asm/          interruptions et routines rapides en assembleur
├── examples/     un exemple par étape (00_fondations…)
├── tools/        convertisseurs PC (fa_conv, à l'étape 1)
├── doc/          tutoriels en PDF
└── publier-github.sh
```

## Publier sur GitHub

```bash
./publier-github.sh
```

Le script crée au besoin le dépôt **public** `fanou27/FanouAGA`, pousse `main` et les tags, puis fait la
Release de la version (fichier `VERSION`) avec `dist/FanouAGA-X.Y.Z.zip` et l'ADF des exemples.
