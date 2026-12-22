#!/bin/sh
# FanouAGA - Le Terrier : prépare les programmes à poser dans Games/Terrier/ de la clé (TERRIER:).
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#   examples/06_terrier/programmes.sh [DOSSIER_RAMSES]     ->  build/terrier-cle/<Nom>/
# Appelé par « make terrier-programmes » ; « make cle-programmes CLE=... » les copie sur la clé.
# Chaque dossier de programmes/ donne terrier.txt + vignette.png + le programme et ses fichiers.
set -e
RAMSES=${1:-../ReliquesRamsesAGA}
P=examples/06_terrier/programmes; S=build/terrier-cle
rm -rf $S; mkdir -p $S
for d in $P/*/; do
    n=$(basename "$d"); J=$S/$n
    case $n in Ramses) [ -x "$RAMSES/build/ramses" ] || { echo "  ($n ignoré : $RAMSES/build/ramses absent)"; continue; } ;; esac
    mkdir -p $J; cp "$d"terrier.txt $J/; [ -f "$d"vignette.png ] && cp "$d"vignette.png $J/
    case $n in
      Ramses)  cp "$RAMSES/build/ramses" $J/; mkdir -p $J/data
               for f in "$RAMSES"/data/*; do case $(basename "$f") in LISEZMOI.txt) ;; *) cp "$f" $J/data/ ;; esac; done ;;
      Hello)   cp build/05_hello/hello data/police.faf $J/ ;;
      Ecran)   cp build/01_ecran/ecran $J/ ;;
      Bobs)    cp build/02_bobs/bobs $J/ ;;
      Sprites) cp build/03_sprites/sprites data/police.faf $J/ ;;
      Son)     cp build/04_son/son data/police.faf data/demo.mod data/demo.fsb $J/ ;;
      *)       for f in "$d"*; do case $(basename "$f") in terrier.txt|vignette.png) ;; *) cp -r "$f" $J/ ;; esac; done ;;
    esac
    echo "  $n"
done
if [ -d build/LaCrypte ]; then cp -r build/LaCrypte $S/; echo "  LaCrypte"; fi
