#!/bin/bash
# FanouAGA - amiberry_terrier.sh : lance Le Terrier dans Amiberry sur le PC (banc d'essai
# plus proche de la THEA1200 que FS-UAE : même émulateur, même format de configuration).
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT.
#
#   tools/amiberry_terrier.sh            (appelé par « make amiberry »)
# Variables (toutes facultatives) :
#   AMIBERRY  le programme (défaut : amiberry, sinon ~/Applications/Amiberry*.AppImage)
#   KS        le Kickstart 3.1 A1200 (défaut : ~/amiga/thea/kick40068.A1200)
#   HDF       l'image du Terrier (défaut : dist/Terrier.hdf)
#   JEUX      le dossier monté en TERRIER: (défaut : Games/Terrier de la clé si elle est
#             branchée, sinon build/terrier-cle)
#   CLE       la clé (défaut : /media/$USER/A1200)
#   SERIE=1   le port série de l'Amiga émulé écoute en TCP (port 1234) ; fa_send s'y relie :
#             make terrier-envoyer ... FA_PORT=socket://localhost:1234
#
# Réglages repris de la THEA1200 et des conseils du groupe : A1200 AGA 68020, 2 Mo chip +
# 8 Mo fast, 50 Hz (PAL), sans JIT, sans « fast copper ».
set -e
cd "$(dirname "$0")/.."
CLE=${CLE:-/media/$USER/A1200}
HDF=$(realpath "${HDF:-dist/Terrier.hdf}")
KS=${KS:-$HOME/amiga/thea/kick40068.A1200}
if [ -z "$JEUX" ]; then
    if [ -d "$CLE/Games/Terrier" ]; then JEUX=$CLE/Games/Terrier; else JEUX=build/terrier-cle; fi
fi
JEUX=$(realpath "$JEUX")
GAMES=$(dirname "$JEUX")
if [ -z "$AMIBERRY" ]; then
    if command -v amiberry >/dev/null; then AMIBERRY=amiberry
    else AMIBERRY=$(ls -1 "$HOME"/Applications/Amiberry*.AppImage "$HOME"/Téléchargements/Amiberry*.AppImage 2>/dev/null | tail -1); fi
fi
[ -n "$AMIBERRY" ] || { echo "Amiberry introuvable : mets l'AppImage dans ~/Applications/ (voir make amiberry-installer)"; exit 1; }
[ -f "$HDF" ] || { echo "$HDF absent : make terrier-hdf"; exit 1; }
[ -f "$KS" ]  || { echo "Kickstart $KS absent : make amiberry KS=/chemin/kick40068.A1200"; exit 1; }
[ -d "$JEUX" ] || { echo "Dossier des jeux $JEUX absent : make terrier-programmes ou branche la clé"; exit 1; }

mkdir -p build/amiberry
U=build/amiberry/terrier.uae
cat > $U <<CFG
config_description=FanouAGA - Le Terrier (banc d'essai PC)
use_gui=no
kickstart_rom_file=$KS
chipset=aga
chipset_compatible=A1200
cpu_type=68ec020
cpu_model=68020
cpu_speed=max
cpu_compatible=false
chipmem_size=4
fastmem_size=8
bogomem_size=0
z3mem_size=0
ntsc=false
cachesize=0
comp_fpu=false
amiberry.force_jit=false
amiberry.force_fpu_jit=false
fast_copper=false
immediate_blits=false
blitter_cycle_exact=false
sound_output=exact
sound_frequency=44100
joyport0=mouse
joyport1=kbd2
hardfile2=rw,DH0:$HDF,32,1,2,512,0,,uae0
uaehf0=hdf,rw,DH0:$HDF,32,1,2,512,0,,uae0
filesystem2=rw,DH1:TERRIER:$JEUX,-128
uaehf1=dir,rw,DH1:TERRIER:$JEUX,-128
filesystem2=rw,DH2:GAMES:$GAMES,-128
uaehf2=dir,rw,DH2:GAMES:$GAMES,-128
CFG

if [ "$SERIE" = 1 ]; then
    # Le port série de l'Amiga émulé écoute en TCP sur le PC (proposé par Amiberry) ;
    # fa_send s'y connecte : make terrier-envoyer ... FA_PORT=socket://localhost:1234
    printf 'serial_port=TCP://0.0.0.0:1234\nserial_on_demand=false\nserial_hardware_ctsrts=false\nserial_direct=true\n' >> $U
    echo "Port série de l'Amiga : TCP 1234 ; côté PC  FA_PORT=socket://localhost:1234"
fi
echo "Amiberry : $AMIBERRY"
echo "  Terrier : $HDF"
echo "  TERRIER: $JEUX"
echo "  Kickstart : $KS"
echo "  config : $U   (F12 : menu d'Amiberry, flèches + Ctrl droit : manette)"
"$AMIBERRY" --config "$(realpath $U)" -r "$KS" -G
