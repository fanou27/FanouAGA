# FanouAGA

Bibliothèque C (et assembleur 68000) d'accès direct au matériel de l'**Amiga 1200** et de son chipset
**AGA** : prise de contrôle de la machine, écran 256 couleurs, copper, blitter, sprites, manette CD32, son.
Elle est faite pour porter des jeux sur un A1200 de base (68EC020 à 14 MHz, 2 Mo de chip, sans fast),
et tourne donc aussi sur la THEA1200 et sous FS-UAE.

Les jeux qui l'utilisent (chacun dans son dépôt) :

| Jeu | Ce qu'il montre de FanouAGA |
|---|---|
| **Les Reliques de Ramsès II** (`ReliquesRamsesAGA`) | le premier : écran AGA, BOBs, sprites, son, moteur isométrique |
| **F-TYPE AGA** (`FTypeAGA`) | shoot'em up : double playfield qui défile, étoiles, sprites multiplexés, HAM8, scores |
| **KumiteAGA** (`KumiteAGA`) | jeu de combat : combattants vectoriels remplis au blitter dans les sprites (`fa_vec`) |
| **Le Terrier** (`examples/06_terrier`) | le menu des jeux, sur la THEA1200 et sur NanoMig (Tang Nano 20K) |
| **FanouNet** (`FanouNet`) | le réseau de la THEA (`fa_net` : les jeux servis par la tour) |
| **AmigaStudio** (`AmigaStudio`) | l'IDE des jeux AGA : chaque projet en garde une copie dans `lib/` (`fa_splash`) |

(c) 2026 ALONSO Stéphane [Fanou] - licence MIT.

Version actuelle : **0.23.0** (`fa_map` : décors en tuiles, `fa_sprset` : images de sprites ; 0.22 : écran de démarrage dans le décor du Terrier).
Les dernières étapes :

| Version | Nouveauté |
|---|---|
| 0.21.0 | `fa_splash` : « Jeu développé avec AmigaStudio By Fanou », le coyote dans son badge |
| 0.20.0 | `fa_vec` : plis des vêtements, ombre au sol, plus rapide (KumiteAGA 0.2) |
| 0.19.0 | `fa_vec` : personnages en vecteurs, arêtes au 68020, remplissage au blitter, dans les sprites |
| 0.18.0 | `fa_net` : les jeux et `fa_link` par le réseau (THEA1200 + Pandory + adaptateur Ethernet) |
| 0.17.x | deux modes d'écran dans la même partie, pause système (`fa_sys_pause`), scores gardés |
| 0.16.x | HAM8 et écran titre 256 couleurs, BOBs en série, la mémoire fast du Terrier |
| 0.10 à 0.15 | double playfield, étoiles, petits objets, BOBs de shoot'em up, sprites multiplexés, collisions |
| 0.9.x | Le Terrier (menu des jeux), La Crypte, WHDLoad, NanoMig |

Tout l'historique : [`CHANGELOG.md`](CHANGELOG.md).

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
| `fa_input` | clavier (interruption CIA-A), souris, joystick, manette CD32 | 0.3.0 |
| `fa_screen`, `fa_palette`, `fa_copper` | écran AGA 8 plans entrelacés en lecture 64 bits, double tampon, palette 24 bits et fondus, listes copper | 0.2.0 |
| `fa_image` | images FAIM produites par `tools/fa_conv.py` | 0.2.0 |
| `fa_blit` | copies, BOB avec masque (8 plans en une opération), restauration du fond, recopie à travers une silhouette | 0.4.0 |
| `fa_sprite` | sprites AGA de 64 pixels, paires de 15 couleurs | 0.5.0 |
| `fa_text` | polices bitmap proportionnelles (accents), `tools/fa_police.py` | 0.5.0 |
| `fa_dpf` | double playfield AGA : décor défilant derrière (16 couleurs, défilement fin au 1/4 de pixel, bandes de parallaxe, dégradé au Copper), jeu devant en double tampon  ; mode fixe (0.14) : décor immobile, 15 couleurs par bande de lignes (~270 couleurs) | 0.10.0 |
| `fa_stars` | champs d'étoiles en couches (parallaxe), au processeur | 0.10.0 |
| `fa_mini` | petits objets (tirs, bonus) au processeur, 8 décalages préparés, plans utilisés seulement | 0.11.0 |
| `fa_spmux` | petits objets sur des sprites matériels multiplexés (balles), rien à effacer ; liste en assembleur, 2 paires (0.15) | 0.13.0 |
| `fa_boxes` | collisions de boîtes en série (tirs contre ennemis), en assembleur | 0.15.0 |
| `fa_ham8` | image plein écran HAM8 ou 256 couleurs (écran titre), outil `tools/fa_ham8.py` (`--indexe` : 256 couleurs, marche partout) | 0.16.2 |
| `fa_vec` | personnages vectoriels : poses en polygones (fichier FAV1), arêtes au 68020 et remplissage au blitter, dans 2 paires de sprites (128 px, 15 couleurs), miroir, double tampon ; plis des vêtements en un blit (0.20) | 0.19.0 |
| `fa_bobs` | BOBs d'un jeu (ennemis, explosions) dessinés au blitter, effacés par rectangles, une liste par tampon | 0.12.0 |
| `fa_audio` | musique ProTracker (ptplayer de Frank Wille, domaine public) et banques de bruitages, `tools/fa_mod.py`, `tools/fa_sons.py` | 0.6.0 |
| `fa_file` | chargement des fichiers, mémoire chip libre, fermeture du Workbench | 0.2.0 |

## Prérequis (tour Linux)

Les outils installés pour Attrape-Étoiles suffisent (`installer-outils.sh`) :
vbcc dans `~/amiga/vbcc`, le NDK 3.2 dans `~/amiga/NDK3.2`, amitools (`xdftool`), FS-UAE, et `zip`.

## Compiler, tester

```bash
make            # lib/fanouaga.lib et les exemples dans build/
make run        # disquette des exemples et lancement du dernier exemple dans FS-UAE
make run EXEMPLE=00_fondations/fondations   # un autre exemple
make run-thea   # le même exemple dans la copie de TA THEA1200 (voir plus bas)
make dist       # dist/FanouAGA-X.Y.Z.zip et l'ADF des exemples, pour la Release GitHub
make clean
```

Dans VS Code : Ctrl+Maj+B compile, « Exécuter la tâche de test » lance FS-UAE.

**L'exemple 00** change la couleur du fond à chaque trame et fait monter et descendre une barre dessinée par
le copper. Échap (ou le bouton gauche de la souris) rend la main : le Shell ou le Workbench doit revenir
intact, clavier compris. Sur la THEA1200 : copier `build/00_fondations/fondations` sur la clé et le lancer
depuis le Shell en profil A1200.

## Le profil THEA1200 (tester sans déplacer la clé USB)

`tools/installer-thea.sh` reproduit la THEA1200 dans FS-UAE à partir de la sauvegarde de sa clé USB :
même Kickstart 3.1 (40.68), même Workbench (disques System et Work convertis de VHD en HDF), carte RTG
uaegfx, 4 Mo de fast pour le Workbench, et le dossier `~/amiga/trv` de la tour monté en `DEV:`.

```bash
bash tools/installer-thea.sh ~/Téléchargements/A1200_tar.gz    # une fois (ou après une mise à jour de la clé)
make run-thea                                                    # puis à chaque essai
```

`make run-thea` compile, écrit `~/amiga/trv/lancer-thea`, et démarre FS-UAE : le Workbench de la THEA1200
lance tout seul le programme dans une fenêtre Shell « FanouAGA - test ». Échap rend la main au Workbench,
F12 puis Q ferme FS-UAE. La clé n'est jamais modifiée ; `~/amiga/thea` contient la ROM et le Workbench sous
licence : il ne va **pas** sur GitHub.

**L'exemple 02** fait rebondir des balles de 32 x 32 en 256 couleurs (BOB) ; haut/bas change leur nombre,
la barre du bas mesure le temps machine.

**L'exemple 01** ouvre un écran 320 x 256 en 256 couleurs (lecture 64 bits), y dessine un dégradé 24 bits
ligne à ligne et un cadre blanc d'un pixel, fait un fondu d'entrée puis un cycle de couleurs (Espace : pause).

## Convertir des images : fa_conv

```bash
sudo apt install python3-pil                       # une fois
python3 tools/fa_conv.py titre.png -o titre.fai    # 256 couleurs au plus, plans entrelacés
python3 tools/fa_conv.py logo.png -o logo.fai --couleurs 32 --tramage
```

Côté Amiga : `fa_image_load("titre.fai", FA_MEM_ANY)` avant `fa_init()`, puis
`fa_pal_set(img->rgb, img->ncolors)` et `fa_image_draw(fa_screen_back(), img, 0, 0)`.

## Le câble série avec la THEA1200 (fa_link, make send)

Une Raspberry Pi Pico 2 branchée sur la THEA1200 (firmware officiel `debugprobe_on_pico2.uf2`) et reliée à la
tour par un adaptateur USB-série 3,3 V : `fa_link` tourne sur la THEA1200, `make send` y envoie le
programme (seuls les fichiers modifiés partent) et le lance. `make cle-thea` copie la disquette `fa_link.adf`
et sa config Amiberry (`serial_port=/dev/ttyACM0`) dans `Games/` de la clé : on la démarre depuis le carrousel.
Guide complet : `doc/Liaison_serie_THEA1200.pdf`.
Essai sans matériel : `bash tools/essai-liaison.sh` puis `make send FA_PORT=/tmp/fa_pc`.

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
├── asm/          interruptions et routines rapides en assembleur ; ptplayer.s (domaine public)
├── examples/     un exemple par étape (00_fondations…)
├── tools/        fa_conv.py (PNG -> FAIM), fa_mod.py (MOD), fa_sons.py (bruitages), demo_son.py,
│                 installer-thea.sh, fa_send.py, essai-liaison.sh,
│                 amiga/fa_link.c, amiga/fa_serie.c, thea-serie.cfg, outils de test série
├── doc/          tutoriels en PDF
└── publier-github.sh
```

## Publier sur GitHub

```bash
./publier-github.sh
```

Le script crée au besoin le dépôt **public** `fanou27/FanouAGA`, pousse `main` et les tags, puis fait la
Release de la version (fichier `VERSION`) avec `dist/FanouAGA-X.Y.Z.zip` et l'ADF des exemples.

## Le Terrier

Un lanceur AGA écrit avec la bibliothèque : le coyote sous la lune, la liste de nos programmes avec
aperçu et description. `make terrier-hdf` fabrique `dist/Terrier.hdf`, que le carrousel de la THEA1200
démarre directement ; `make cle-terrier CLE=/media/...` le pose dans Games/. L'image ne contient que
le Terrier et fa_link (en fenêtre, quitté par Tir) ; les jeux vivent dans `Games/Terrier/` de la clé
(`make cle-programmes`, ou par le câble depuis fa_link), jeux WHDLoad compris (`make terrier-whd`).
`make ranger-cle` range Games/. Guide : `doc/FanouAGA_Le_Terrier_ranger_et_ajouter.pdf`. Voir
`examples/06_terrier/LisezMoi.txt` pour y ajouter ses programmes ou ses jeux WHDLoad.

### Le Terrier sur NanoMig (Tang Nano 20K)

Le même Terrier tourne sur l'Amiga FPGA [NanoMig](https://github.com/MiSTle-Dev/NanoMig) (core AGA).
`make terrier-nanomig CLE=/media/fanou/A1200` fabrique `dist/dh0.hdf`, un disque dur autonome qui
contient le menu, WHDLoad et **tous les jeux** de `Games/Terrier` de la clé ; `make nanomig-sd SD=...`
le copie à la racine de la carte SD, que NanoMig monte en DH0: au démarrage. Un jeu de plus :
`make nanomig-ajouter JEU=~/amiga/mesjeux/OutRun`. Le Workbench de la THEA (`WB=...`) peut être rangé
sur le même disque et lancé depuis le Terrier. Les vieux jeux qui prennent toute la machine
(Turrican) se lancent avec `propre=oui` : le Terrier redémarre l'Amiga avant.
Guide : `doc/FanouAGA_NanoMig_Tang_Nano_20K.pdf`.
