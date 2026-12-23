#!/bin/sh
# FanouAGA - Le Terrier : fabrique l'image disque dur (FFS de la ROM, sans RDB, amorçable).
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#   examples/06_terrier/fabriquer.sh SORTIE.hdf [DOSSIER_RAMSES] [TAILLE, 10M par défaut]
# Appelé par « make terrier-hdf ». Depuis la 0.9.1, l'image ne contient que le Terrier et
# fa_link (entrees/fa_link) : les jeux et les exemples vont dans Games/Terrier/ de la clé
# (programmes/, make cle-programmes). Chaque dossier de entrees/ devient Jeux/<nom>/.
# Ramsès ne sert plus qu'à la musique du menu (data/ramses.mod).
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
# PART=1 (make terrier-nanomig) : image RDB (un disque entier, partition DH0), pour NanoMig/MiSTer
if [ "$PART" = 1 ]; then
    rdbtool "$HDF" create size=$TAILLE + init + add size=100% name=DH0 dostype=0x444f5301 bootable=1 >/dev/null
    X="xdftool $HDF open part=DH0"
    $X + format "Terrier" ffs + makedir s + makedir Jeux + makedir Devs >/dev/null
else
    X="xdftool $HDF"
    $X create size=$TAILLE + format "Terrier" ffs + makedir s + makedir Jeux + makedir Devs >/dev/null
fi
printf 'terrier >NIL:\n' > $B/startup
w() { $X + write "$1" "$2" >/dev/null; }
w $B/startup s/startup-sequence
w build/06_terrier/terrier terrier
w data/police.faf police.faf
w $B/scene.fai scene.fai
# serial.device (pas dans la ROM 3.1) : celui de TA THEA, pour fa_link (jamais publié)
if [ "$SANS_LINK" = 1 ]; then :
elif [ -f build/serial.device ]; then w build/serial.device Devs/serial.device
else echo "  (build/serial.device absent : fa_link ne pourra pas ouvrir le port série)"; fi
if [ -f "$RAMSES/data/ramses.mod" ]; then w "$RAMSES/data/ramses.mod" musique.mod; else w data/demo.mod musique.mod; fi
for d in $T/entrees/*/; do
    n=$(basename "$d"); J=Jeux/$n
    # SANS_LINK=1 : pas de fa_link (NanoMig n'a pas de vrai port série)
    [ "$n" = fa_link ] && [ "$SANS_LINK" = 1 ] && continue
    $X + makedir $J >/dev/null
    w "$d/terrier.txt" $J/terrier.txt
    if [ -f "$d/vignette.png" ]; then
        python3 -W ignore tools/fa_conv.py "$d/vignette.png" -o $B/$n.fai --couleurs 128 >/dev/null
        w $B/$n.fai $J/vignette.fai
    fi
    case $n in
      fa_link) w build/fa_link $J/fa_link ;;
      *)       # entrée ajoutée à la main : tout le contenu du dossier
               for f in "$d"*; do b=$(basename "$f"); case $b in terrier.txt|vignette.png|*.py) ;; *) [ -f "$f" ] && w "$f" $J/$b ;; esac; done ;;
    esac
    echo "  Jeux/$n"
done
# local/ : tout, sous-dossiers compris ; les vignette.png deviennent vignette.fai
if [ -d $T/local ]; then
    ( cd $T/local && find . -mindepth 1 -type d | sort ) | while read -r r; do
        $X + makedir "${r#./}" >/dev/null 2>&1 || true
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
$X + info | head -2
