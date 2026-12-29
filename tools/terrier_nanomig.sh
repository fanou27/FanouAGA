#!/bin/bash
# FanouAGA - Le Terrier pour NanoMig (Tang Nano 20K) : un disque dur dh0.hdf autonome.
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#
#   make terrier-nanomig [CLE=/media/fanou/A1200] [JEUX=dossier] [NANO_TAILLE=512M]
#        -> dist/dh0.hdf : à copier à la racine de la carte SD de la Nano
#   make nanomig-ajouter JEU=~/amiga/mesjeux/OutRun      ajoute (ou remplace) un jeu dans dist/dh0.hdf
#
# NanoMig n'a ni clé USB ni dossier partagé : tout est DANS l'image (Jeux/<Nom>/), au même
# format que Games/Terrier/ de la clé THEA (terrier.txt + vignette + fichiers du jeu).
# Image RDB (disque entier, partition DH0 amorçable, FFS de la ROM) : c'est ce qu'attend
# l'IDE de NanoMig. Pas de fa_link ni de serial.device (pas de vrai port série sur la Nano).
# Les jeux viennent, dans l'ordre : JEUX=..., sinon Games/Terrier de la clé (CLE=...),
# sinon build/terrier-cle (Ramsès, la Crypte, les exemples).
set -e
MODE=${1:-tout}; HDF=${HDF:-dist/dh0.hdf}
X="xdftool $HDF open part=DH0"

# copie un dossier de jeu du PC dans Jeux/<nom>/ de l'image (sous-dossiers compris)
copier_jeu() {
    local src=${1%/} n; n=$(basename "$src")
    [ -f "$src/terrier.txt" ] || { echo "  ($n ignoré : pas de terrier.txt)"; return 0; }
    # 0.17.1 : les scores (*.sco) déjà dans l'image restent
    local G; G=$(mktemp -d)
    python3 tools/garder_sauvegardes.py extraire "$HDF" "$G" >/dev/null 2>&1 || true
    $X + delete "Jeux/$n" all >/dev/null 2>&1 || true
    $X + makedir "Jeux/$n" >/dev/null
    ( cd "$src" && find . -mindepth 1 -type d | sort ) | while read -r r; do
        $X + makedir "Jeux/$n/${r#./}" >/dev/null
    done
    ( cd "$src" && find . -type f | sort ) | while read -r r; do
        r=${r#./}
        case $r in
          vignette.png)  # la clé a déjà vignette.fai ; sinon on convertit
              [ -f "$src/vignette.fai" ] && continue
              python3 -W ignore tools/fa_conv.py "$src/$r" -o build/nanomig-vignette.fai --couleurs 128 >/dev/null
              $X + write build/nanomig-vignette.fai "Jeux/$n/vignette.fai" >/dev/null ;;
          *.py) ;;
          *) $X + write "$src/$r" "Jeux/$n/$r" >/dev/null ;;
        esac
    done
    [ -d "$G/Jeux/$n" ] && python3 tools/garder_sauvegardes.py remettre "$HDF" "$G" | grep -v "^0 " || true
    rm -rf "$G"
    echo "  Jeux/$n ($(du -sh "$src" | cut -f1))"
}

if [ "$MODE" = sd ]; then
    # 0.17.1 : copier dh0.hdf sur la carte SD SANS perdre les scores écrits sur la Nano / la 60K
    SD=${2%/}
    [ -n "$SD" ] && [ -d "$SD" ] || { echo "Carte SD introuvable : make nanomig-sd SD=/media/fanou/..."; exit 1; }
    if [ -f "$SD/dh0.hdf" ]; then
        G=$(mktemp -d)
        echo "Scores de la carte SD :"
        python3 tools/garder_sauvegardes.py extraire "$SD/dh0.hdf" "$G"
        python3 tools/garder_sauvegardes.py remettre "$HDF" "$G"
        rm -rf "$G"
    fi
    cp "$HDF" "$SD/dh0.hdf" && sync && echo "dh0.hdf copié sur $SD : tu peux retirer la carte."
    exit 0
elif [ "$MODE" = ajouter ]; then
    [ -f "$HDF" ] || { echo "$HDF absent : fais d'abord make terrier-nanomig"; exit 1; }
    [ -n "$2" ] && [ -d "$2" ] || { echo "make nanomig-ajouter JEU=dossier_du_jeu"; exit 1; }
    copier_jeu "$2"
else
    if   [ -n "$JEUX" ]; then SRC=$JEUX
    elif [ -n "$CLE" ]; then
        SRC=$CLE/Games/Terrier
        # 0.9.4 : plus de repli silencieux, sinon OutRun et les autres disparaissent
        [ -d "$SRC" ] || { echo "Clé introuvable : $SRC (branche la clé A1200, ou udisksctl mount -b /dev/sda1)"; exit 1; }
    else SRC=build/terrier-cle; fi
    [ -d "$SRC" ] || { echo "Pas de jeux : $SRC absent (make terrier-programmes)"; exit 1; }
    echo "Image $HDF ($NANO_TAILLE), jeux pris dans $SRC"
    PART=1 SANS_LINK=1 sh examples/06_terrier/fabriquer.sh "$HDF" "$RAMSES" "$NANO_TAILLE"
    # SANS="..." : dossiers laissés de côté (par défaut les exemples de la bibliothèque)
    SANS=${SANS-"Bobs Ecran Hello Son Sprites Essai"}
    for d in "$SRC"/*/; do
        case " $SANS " in *" $(basename "$d") "*) echo "  ($(basename "$d") laissé de côté)"; continue ;; esac
        copier_jeu "$d"
    done
    # WB=image du Workbench (wb-nano.hdf) : tout son contenu va dans Workbench/ de l'image,
    # sur le même disque que le Terrier (NanoMig ne monte pas toujours le second disque dur)
    WB=${WB-$HOME/amiga/thea/wb-nano.hdf}
    if [ -f "$WB" ]; then
        T=$(mktemp -d); xdftool "$WB" open part=0 + unpack "$T" >/dev/null
        V=$(find "$T" -mindepth 1 -maxdepth 1 -type d | head -1)
        $X + write "$V" Workbench >/dev/null && echo "  Workbench/ ($(du -sh "$V" | cut -f1), pris dans $WB)"
        # les icônes : celle du disque, et un tiroir « Workbench » qui ouvre System, Prefs, Utilities...
        [ -f "$V/Disk.info" ]   && $X + write "$V/Disk.info" Disk.info >/dev/null
        [ -f "$V/System.info" ] && $X + write "$V/System.info" Workbench.info >/dev/null
        rm -rf "$T"
    fi
    # PLUS="dossier ..." : des jeux en plus, pris sur le PC (ex. ~/amiga/mesjeux/Workbench)
    for d in $PLUS; do copier_jeu "$d"; done
fi
$X + info | tail -3
echo "-> copie $HDF à la racine de la carte SD de la Nano (nom : dh0.hdf)."
