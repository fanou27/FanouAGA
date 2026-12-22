#!/bin/bash
# FanouAGA - ranger_cle.sh : range le dossier Games/ de la clé de la THEA1200.
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#   tools/ranger_cle.sh /media/fanou/A1200        montre ce qui serait déplacé (rien ne bouge)
#   tools/ranger_cle.sh /media/fanou/A1200 oui    déplace. Rien n'est jamais effacé.
#
# Après le rangement, Games/ contient :
#   Terrier.hdf, Terrier.cfg   le Terrier (à lancer depuis le carrousel), avec fa_link dedans
#   Terrier/                   TERRIER: : les programmes du Terrier (Ramses, LaCrypte, Hello...)
#   Jeux/                      les jeux du carrousel (.adf, .lha, .hdf, .m3u, dossiers), chacun
#                              avec son .cfg s'il en a un
#   Outils/                    fa_link.adf et fa_serie.adf (secours, sans le Terrier)
#   Archives/                  ce que le Terrier remplace désormais (FanouHello, Ramsès en
#                              .adf/.lha/.hdf) : à effacer quand tout marche
CLE=${1%/}; FAIRE=$2
G="$CLE/Games"
[ -n "$CLE" ] && [ -d "$G" ] || { echo "Games/ introuvable : tools/ranger_cle.sh /media/fanou/A1200"; exit 1; }
shopt -s nullglob nocasematch
n=0
for f in "$G"/*; do
    b=$(basename "$f")
    case "$b" in
      Terrier.hdf|Terrier.cfg|Terrier|Jeux|Outils|Archives|.*) continue ;;
      fa_link.*|fa_serie.*)               d=Outils ;;
      FanouHello*|ReliquesRamses*)        d=Archives ;;
      *.adf|*.adz|*.dms|*.lha|*.lzx|*.zip|*.hdf|*.hdz|*.m3u|*.cue|*.iso|*.cfg|*.uae) d=Jeux ;;
      *) [ -d "$f" ] && d=Jeux || { echo "  laissé : $b"; continue; } ;;
    esac
    echo "  $b  ->  Games/$d/"
    n=$((n + 1))
    if [ "$FAIRE" = oui ]; then
        mkdir -p "$G/$d"
        if [ -e "$G/$d/$b" ]; then echo "    (déjà dans Games/$d/ : laissé à sa place)"; else mv "$f" "$G/$d/"; fi
    fi
done
mkdir -p "$G/Terrier" 2>/dev/null || true
if [ "$n" = 0 ]; then echo "Rien à ranger : Games/ est déjà propre."
elif [ "$FAIRE" = oui ]; then sync; echo "$n éléments rangés. Démonte la clé avant de la retirer : gio mount -u \"$CLE\""
else echo "$n éléments à ranger. Pour le faire : make ranger-cle CLE=\"$CLE\" OUI=1"; fi
