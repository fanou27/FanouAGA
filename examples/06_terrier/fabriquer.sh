#!/bin/sh
# FanouAGA - Le Terrier : fabrique l'image disque dur (FFS de la ROM, sans RDB, amorçable).
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#   examples/06_terrier/fabriquer.sh SORTIE.hdf [DOSSIER_RAMSES] [TAILLE, 10M par défaut]
# Appelé par « make terrier-hdf ». Chaque dossier de entrees/ devient Jeux/<nom>/ avec son
# terrier.txt et sa vignette ; les programmes et leurs données sont copiés selon le nom.
# Le dossier local/ (jamais publié : .gitignore) est recopié tel quel à la racine de l'image :
#   local/Jeux/<jeu>/   un jeu à toi (avec terrier.txt et vignette.png), sous-dossiers compris
#   local/C/WHDLoad     WHDLoad, pour les jeux installés (lancer=WHDLoad Jeu.slave PRELOAD)
#   local/Devs/Kickstarts/...  ce que WHDLoad demande (Kickstarts de TA THEA)
set -e
HDF=$1; RAMSES=${2:-../ReliquesRamsesAGA}; TAILLE=${3:-10M}
T=examples/06_terrier; B=build/terrier
mkdir -p $B dist; rm -f "$HDF"
# le décor est livré (scene.png) ; scene.py le refait (il faut python3-cairocffi)
[ -f $T/scene.png ] && cp $T/scene.png $B/scene.png || python3 $T/scene.py $B/scene.png
python3 -W ignore tools/fa_conv.py $B/scene.png -o $B/scene.fai --couleurs 112 >/dev/null
xdftool "$HDF" create size=$TAILLE + format "Terrier" ffs + makedir s + makedir Jeux >/dev/null
printf 'terrier\n' > $B/startup
w() { xdftool "$HDF" write "$1" "$2" >/dev/null; }
w $B/startup s/startup-sequence
w build/06_terrier/terrier terrier
w data/police.faf police.faf
w $B/scene.fai scene.fai
if [ -f "$RAMSES/data/ramses.mod" ]; then w "$RAMSES/data/ramses.mod" musique.mod; else w data/demo.mod musique.mod; fi
for d in $T/entrees/*/; do
    n=$(basename "$d"); J=Jeux/$n
    case $n in ramses) [ -x "$RAMSES/build/ramses" ] || { echo "  ($n ignoré : $RAMSES/build/ramses absent)"; continue; } ;; esac
    xdftool "$HDF" makedir $J >/dev/null
    w "$d/terrier.txt" $J/terrier.txt
    if [ -f "$d/vignette.png" ]; then
        python3 -W ignore tools/fa_conv.py "$d/vignette.png" -o $B/$n.fai --couleurs 128 >/dev/null
        w $B/$n.fai $J/vignette.fai
    fi
    case $n in
      ramses)  w "$RAMSES/build/ramses" $J/ramses; xdftool "$HDF" makedir $J/data >/dev/null
               for f in "$RAMSES"/data/*; do case $(basename "$f") in LISEZMOI.txt) ;; *) w "$f" $J/data/$(basename "$f") ;; esac; done ;;
      hello)   w build/05_hello/hello $J/hello; w data/police.faf $J/police.faf ;;
      ecran)   w build/01_ecran/ecran $J/ecran ;;
      bobs)    w build/02_bobs/bobs $J/bobs ;;
      sprites) w build/03_sprites/sprites $J/sprites; w data/police.faf $J/police.faf ;;
      son)     w build/04_son/son $J/son; for f in police.faf demo.mod demo.fsb; do w data/$f $J/$f; done ;;
      *)       # entrée ajoutée à la main : tout le contenu du dossier
               for f in "$d"*; do b=$(basename "$f"); case $b in terrier.txt|vignette.png) ;; *) [ -f "$f" ] && w "$f" $J/$b ;; esac; done ;;
    esac
    echo "  Jeux/$n"
done
# local/ : tout, sous-dossiers compris ; les vignette.png deviennent vignette.fai
if [ -d $T/local ]; then
    ( cd $T/local && find . -mindepth 1 -type d | sort ) | while read -r r; do
        xdftool "$HDF" makedir "${r#./}" >/dev/null 2>&1 || true
    done
    ( cd $T/local && find . -type f | sort ) | while read -r r; do
        r=${r#./}
        case $r in
          */vignette.png) python3 -W ignore tools/fa_conv.py "$T/local/$r" -o $B/local.fai --couleurs 128 >/dev/null
                          w $B/local.fai "${r%.png}.fai" ;;
          *) w "$T/local/$r" "$r" ;;
        esac
    done
    echo "  local/ : $(cd $T/local && find . -type f | wc -l) fichiers"
fi
xdftool "$HDF" info | head -2
