# FanouAGA - Makefile (tour Linux : vbcc, vasm, vlink, NDK 3.2, amitools, FS-UAE)
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
#
#   make            la bibliothèque lib/fanouaga.lib et les exemples
#   make adf        la disquette build/fanouaga-exemples.adf (exemples, démarrage auto)
#   make run        lance un exemple dans FS-UAE (A1200) : make run EXEMPLE=00_fondations/fondations
#                   (par défaut le dernier, 04_son/son)
#   make sons       recalcule data/demo.mod et data/demo.fsb (tools/demo_son.py)
#   make run-thea   lance l'exemple dans la copie de la THEA1200 (tools/installer-thea.sh)
#   make send       envoie l'exemple à fa_link sur la THEA1200 (câble série) et le lance
#   make dist       archive de la version pour la Release GitHub
#   make clean      efface ce qui est produit

VBCC ?= $(HOME)/amiga/vbcc
NDK  ?= $(HOME)/amiga/NDK3.2
export VBCC
export PATH := $(VBCC)/bin:$(HOME)/.local/bin:$(PATH)

CC      = vc
CFLAGS  = +aos68k -c99 -O2 -cpu=68020 -Iinclude -I$(NDK)/Include_H
AS      = vasmm68k_mot
ASFLAGS = -quiet -Fhunk -m68020 -nowarn=62
LDLIBS  = -lamiga

MODULES = fa_sys fa_mem fa_time fa_input fa_copper fa_screen fa_palette fa_file fa_image fa_blit fa_sprite fa_text fa_audio fa_dpf fa_stars fa_mini fa_bobs fa_spmux fa_ham8 fa_vec fa_splash fa_map
ASMS    = fa_sys_asm fa_input_asm ptplayer fa_mini_asm fa_spmux_asm fa_stars_asm fa_boxes_asm fa_bobs_asm fa_vec_asm
OBJS    = $(MODULES:%=build/obj/%.o) $(ASMS:%=build/obj/%.o)
LIB     = lib/fanouaga.lib

EXEMPLES = 00_fondations/fondations 01_ecran/ecran 02_bobs/bobs 03_sprites/sprites 04_son/son 05_hello/hello 06_terrier/terrier 07_crypte/crypte 08_defilement/defilement 09_console/carrousel 09_console/retour
# celui que lancent make run et make run-thea :
EXEMPLE ?= 04_son/son
# les données des exemples (police, musique, bruitages), à côté de l'exécutable
DONNEES = data/police.faf data/demo.mod data/demo.fsb

all: $(LIB) $(EXEMPLES:%=build/%) build/fa_link build/fa_net

# fa_link : le récepteur série à lancer sur la THEA1200 (voir tools/fa_send.py)
build/fa_link: tools/amiga/fa_link.c | build/obj
	$(CC) +aos68k -c99 -O2 -cpu=68000 -I$(NDK)/Include_H $< -o $@ -lamiga

# 0.18 : fa_net, la même chose PAR LE RÉSEAU (bsdsocket.library), voir tools/fa_netserve.py.
# Les messages ont des accents : la source (UTF-8) passe en Latin-1, le jeu de l'Amiga.
build/fa_net: tools/amiga/fa_net.c | build/obj
	iconv -f utf-8 -t latin1 $< > build/obj/fa_net_l1.c
	$(CC) +aos68k -c99 -O2 -cpu=68000 -I$(NDK)/Include_H build/obj/fa_net_l1.c -o $@ -lamiga

build/obj/%.o: src/%.c include/*.h src/fa_interne.h | build/obj
	$(CC) $(CFLAGS) -c $< -o $@

build/obj/%.o: asm/%.s | build/obj
	$(AS) $(ASFLAGS) $< -o $@

# Une bibliothèque Amiga au format « hunk » n'est que la suite des fichiers objets.
$(LIB): $(OBJS) | lib
	cat $(OBJS) > $@

build/%: examples/%.c $(LIB)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(LIB) -o $@ $(LDLIBS)

build/obj lib:
	mkdir -p $@

# Disquette de démarrage de fa_link pour la THEA1200 : sans Workbench, toute la chip est libre.
LINK_ADF = build/fa_link.adf
# serial.device n'est pas dans la ROM 3.1 : on le prend dans le système de TA THEA1200
# (fichier sous licence : il reste chez toi, jamais sur GitHub).
build/serial.device:
	@test -f $(THEA)/thea1200_system.hdf || { echo "Il manque $(THEA)/thea1200_system.hdf (tools/installer-thea.sh)"; exit 1; }
	xdftool $(THEA)/thea1200_system.hdf read DEVS/serial.device $@

link-adf: build/fa_link build/serial.device
	rm -f $(LINK_ADF)
	xdftool $(LINK_ADF) create + format "FaLink" + boot install + makedir s + makedir devs
	printf 'fa_link\n' > build/link-startup
	xdftool $(LINK_ADF) write build/link-startup s/startup-sequence + write build/fa_link fa_link \
		+ write build/serial.device devs/serial.device

# Disquette de test du port série : envoie « bonjour ici TheA1200 » toutes les 10 s,
# affiche ce qui arrive. À mettre dans Games/ de la clé avec tools/fa_serie.cfg.
build/fa_serie: tools/amiga/fa_serie.c | build/obj
	$(CC) +aos68k -c99 -O2 -cpu=68000 -I$(NDK)/Include_H $< -o $@ -lamiga

serie-adf: build/fa_serie build/serial.device
	rm -f build/fa_serie.adf
	xdftool build/fa_serie.adf create + format "FaSerie" + boot install + makedir s + makedir devs
	printf 'fa_serie\n' > build/serie-startup
	xdftool build/fa_serie.adf write build/serie-startup s/startup-sequence + write build/fa_serie fa_serie \
		+ write build/serial.device devs/serial.device

# Copie les deux disquettes et leur config Amiberry dans Games/ de la clé du Workbench
# THEA1200 (branchée sur la tour). Le .cfg porte le même nom que la disquette :
# c'est lui qui relie le port série de l'Amiga à la Pico (serial_port=/dev/ttyACM0).
CLE ?= $(patsubst %/thea1200_system.uae,%,$(firstword $(wildcard /media/$(USER)/*/thea1200_system.uae)))
# La disquette mise dans DF1: quand fa_link est lancé depuis le carrousel (make cle-thea DF1_THEA=...)
DF1_THEA ?= ReliquesRamses.adf
cle-thea: link-adf serie-adf
	@test -n "$(CLE)" -a -f "$(CLE)/thea1200_system.uae" || { echo "Clé THEA1200 introuvable : branche-la, ou make cle-thea CLE=/media/..."; exit 1; }
	mkdir -p "$(CLE)/Games/Outils"
	cp $(LINK_ADF) "$(CLE)/Games/Outils/fa_link.adf"
	cp tools/thea-serie.cfg "$(CLE)/Games/Outils/fa_link.cfg"
	@# la clé vue par la THEA1200 : /tmp/mnt/usb0 (README de Potion1, M. Olejnik) ;
	@# DF1: = Games/$(DF1_THEA), GAMES: = le dossier Games/ (lecture et écriture)
	printf 'nr_floppies=2\nfloppy1=/tmp/mnt/usb0/Games/$(DF1_THEA)\nfloppy1type=0\nfilesystem2=rw,DH0:GAMES:/tmp/mnt/usb0/Games,-128\nuaehf0=dir,rw,DH0:GAMES:/tmp/mnt/usb0/Games,-128\n' >> "$(CLE)/Games/Outils/fa_link.cfg"
	cp build/fa_serie.adf "$(CLE)/Games/Outils/fa_serie.adf"
	cp tools/thea-serie.cfg "$(CLE)/Games/Outils/fa_serie.cfg"
	@xdftool "$(CLE)/Games/Outils/fa_link.adf" read fa_link build/verif-fa_link >/dev/null
	@echo "Sur la clé : $$(grep -a -o 'fa_link 1\.[0-9]*' build/verif-fa_link | head -1)"
	@echo "fa_link.cfg : DF1: = Games/$(DF1_THEA), GAMES: = Games/"
	@# éjection propre : n'écrit que ce qui reste pour la clé (pas de sync général)
	@gio mount -u "$(CLE)" 2>/dev/null || udisksctl unmount -p "$$(findmnt -n -o SOURCE --target "$(CLE)" | sed 's#/dev/##;s#^#block_devices/#')" >/dev/null 2>&1 \
		&& echo "Clé éjectée : tu peux la retirer." \
		|| echo "Éjecte la clé depuis le gestionnaire de fichiers avant de la retirer."


ADF = build/fanouaga-exemples.adf
adf: all
	rm -f $(ADF)
	xdftool $(ADF) create + format "FanouAGA" + boot install
	xdftool $(ADF) makedir s
	printf '$(notdir $(EXEMPLE))\n' > build/startup-sequence
	xdftool $(ADF) write build/startup-sequence s/startup-sequence
	xdftool $(ADF) write build/00_fondations/fondations fondations
	xdftool $(ADF) write build/01_ecran/ecran ecran
	xdftool $(ADF) write build/02_bobs/bobs bobs
	xdftool $(ADF) write build/03_sprites/sprites sprites
	xdftool $(ADF) write build/04_son/son son
	for f in $(DONNEES); do xdftool $(ADF) write $$f $$(basename $$f); done
	xdftool $(ADF) write build/fa_link fa_link

# Exemple 05 « Fanou Say Hello Amiga », prêt pour le carrousel de la THEA1200 :
#   make send-hello   l'archive (quelques Ko) dans Games/ par le câble, fa_link lancé
#   make hello-adf    la même chose en disquette amorçable (880 Ko, environ 2 min par le câble avec fa_link 1.5)
# L'archive contient S/startup-sequence : la THEA la monte comme disque et la démarre.
HELLO_LHA = dist/FanouHello.lha
HELLO_ADF = dist/FanouHello.adf
hello-lha: build/05_hello/hello
	rm -rf build/hello && mkdir -p build/hello/FanouHello build/hello/S dist
	cp build/05_hello/hello data/police.faf build/hello/FanouHello/
	printf 'cd FanouHello\nhello\n' > build/hello/S/startup-sequence
	python3 tools/lha.py $(HELLO_LHA) build/hello/FanouHello build/hello/S
	@lha t $(HELLO_LHA) >/dev/null && echo "Archive relue par lha : intacte."
hello-adf: build/05_hello/hello
	mkdir -p dist && rm -f $(HELLO_ADF)
	xdftool $(HELLO_ADF) create + format "FanouHello" + boot install + makedir s
	printf 'hello\n' > build/hello-startup
	xdftool $(HELLO_ADF) write build/hello-startup s/startup-sequence + write build/05_hello/hello hello + write data/police.faf police.faf
send-hello: hello-lha
	python3 tools/fa_send.py --port $(FA_PORT) --fichier $(HELLO_LHA)=GAMES:FanouHello.lha
send-hello-adf: hello-adf
	python3 tools/fa_send.py --port $(FA_PORT) --fichier $(HELLO_ADF)=GAMES:FanouHello.adf

# Mesure du débit du câble : 60 Ko aléatoires envoyés dans RAM:, pour plusieurs tailles de trame.
#   make bench                    (fa_link lancé sur la THEA1200)
#   make bench BLOCS="128 192"    (tailles à essayer)
BLOCS ?= 128 192 256
bench:
	@mkdir -p build && head -c 60000 /dev/urandom > build/bench.bin
	@for b in $(BLOCS); do head -c 60000 /dev/urandom > build/bench.bin; printf "trames de %4s octets :" $$b; \
	  FA_BLOC=$$b python3 tools/fa_send.py --port $(FA_PORT) --fichier build/bench.bin=RAM:bench.bin 2>&1 \
	  | tr '\r' '\n' | grep -E "octets en|fa_send :" | sed 's/.*octets en/ /' | tail -1; done

# Le Terrier : un lanceur AGA (le coyote de Fanou sous la lune) et nos programmes, dans une image
# disque dur pour le carrousel de la THEA1200. Ramsès est pris dans $(RAMSES) s'il est compilé.
#   make terrier-hdf      dist/Terrier.hdf (environ 10 Mo)
#   make cle-terrier CLE=/media/...   copie dans Games/ de la clé
RAMSES ?= ../ReliquesRamsesAGA
TERRIER_HDF = dist/Terrier.hdf
TERRIER_TAILLE ?= 10M
terrier-hdf: all
	@[ -f build/serial.device ] || $(MAKE) build/serial.device || true
	sh examples/06_terrier/fabriquer.sh $(TERRIER_HDF) $(RAMSES) $(TERRIER_TAILLE)
cle-terrier: terrier-hdf
	@test -n "$(CLE)" -a -d "$(CLE)/Games" || { echo "Clé THEA1200 introuvable : make cle-terrier CLE=/media/..."; exit 1; }
	cp $(TERRIER_HDF) "$(CLE)/Games/"
	@# Terrier.cfg : la config THEA (comme fa_link.cfg) + TERRIER: = Games/Terrier/ de la clé,
	@# pour y ajouter des jeux sans refaire l'image (make terrier-ajouter / terrier-envoyer).
	mkdir -p "$(CLE)/Games/Terrier"
	cp tools/thea-serie.cfg "$(CLE)/Games/Terrier.cfg"
	@# + GAMES: = tout Games/ (pour make send-... quand fa_link tourne dans le Terrier)
	printf $(TERRIER_CFG_LIGNES) >> "$(CLE)/Games/Terrier.cfg"
	@if command -v gio >/dev/null; then gio mount -u "$(CLE)" 2>/dev/null || true; fi
	@echo "Games/Terrier.hdf, Terrier.cfg et Games/Terrier/ en place ; clé démontée."
# Réparer seulement Games/Terrier.cfg (la THEA le réécrit si on ouvre « Réglages du jeu »
# pendant le Terrier : les lignes TERRIER:/GAMES: disparaissent et seul fa_link reste au menu).
# 0.16.1 : vérifie aussi les 8 Mo de mémoire fast (fastmem_size=8) : sans elle, les jeux du
# Terrier vont deux fois moins vite.
#   make terrier-cfg CLE=/media/fanou/A1200        vérifie, répare si besoin ; ne démonte pas la clé
TERRIER_CFG_LIGNES = 'filesystem2=rw,DH1:TERRIER:/tmp/mnt/usb0/Games/Terrier,-128\nuaehf1=dir,rw,DH1:TERRIER:/tmp/mnt/usb0/Games/Terrier,-128\nfilesystem2=rw,DH2:GAMES:/tmp/mnt/usb0/Games,-128\nuaehf2=dir,rw,DH2:GAMES:/tmp/mnt/usb0/Games,-128\n'
terrier-cfg:
	@test -n "$(CLE)" -a -d "$(CLE)/Games" || { echo "Clé THEA1200 introuvable : make terrier-cfg CLE=/media/..."; exit 1; }
	@n=$$(grep -c -E "TERRIER|GAMES" "$(CLE)/Games/Terrier.cfg" 2>/dev/null); n=$${n:-0}; \
	f=$$(grep -c "^fastmem_size=8" "$(CLE)/Games/Terrier.cfg" 2>/dev/null); f=$${f:-0}; \
	if [ "$$n" -ge 4 ] && [ "$$f" -ge 1 ]; then echo "Terrier.cfg est bon ($$n lignes TERRIER/GAMES, 8 Mo de mémoire fast) : rien à faire."; \
	else cp "$(CLE)/Games/Terrier.cfg" "$(CLE)/Games/Terrier.cfg.thea" 2>/dev/null || true; \
	     cp tools/thea-serie.cfg "$(CLE)/Games/Terrier.cfg" && printf $(TERRIER_CFG_LIGNES) >> "$(CLE)/Games/Terrier.cfg" && sync; \
	     echo "Terrier.cfg réparé (la version écrite par la THEA est gardée dans Terrier.cfg.thea)."; fi

# Ajouter un programme dans Games/Terrier/ (sans refaire l'image) : JEU = un dossier avec terrier.txt
#   make terrier-ajouter JEU=~/amiga/mesjeux/Pinball CLE=/media/fanou/A1200   (clé branchée au PC)
#   make terrier-envoyer JEU=~/amiga/mesjeux/Pinball                          (par le câble, fa_link)
terrier-ajouter:
	python3 tools/terrier_jeu.py "$(JEU)" --cle "$(CLE)"
terrier-envoyer:
	python3 tools/terrier_jeu.py "$(JEU)" --cable --port $(FA_PORT)
# 0.18 : par le réseau (THEA + Pandory + Amiberry FanouNet) : sur l'Amiga, lancer fa_net
terrier-reseau:
	python3 tools/fa_netserve.py --terrier "$(JEU)"
# l'entrée « fa_net » du Terrier (à mettre dans Games/Terrier/ ; FanouNet le fait) ;
# fa_net.cfg contient l'adresse de la tour : FA_NET_SERVEUR=192.168.1.95 pour la choisir
FA_NET_SERVEUR ?= $(shell hostname -I 2>/dev/null | cut -d' ' -f1)
terrier-fa_net: build/fa_net
	rm -rf build/terrier/fa_net && mkdir -p build/terrier/fa_net
	cp build/fa_net tools/terrier-fa_net/terrier.txt tools/terrier-fa_net/vignette.png build/terrier/fa_net/
	printf 'serveur=%s\nport=6800\n' "$(FA_NET_SERVEUR)" > build/terrier/fa_net/fa_net.cfg
# (pas depuis fa_link du Terrier : on ne réécrit pas l'image qui tourne ; fa_link.adf du carrousel)
send-terrier: terrier-hdf
	python3 tools/fa_send.py --port $(FA_PORT) --fichier $(TERRIER_HDF)=GAMES:Terrier.hdf
# 0.9.1 : les jeux et les exemples ne sont plus dans l'image, mais dans Games/Terrier/ de la clé :
#   make terrier-programmes                       build/terrier-cle/ (Ramses, LaCrypte, Hello, exemples)
#   make cle-programmes CLE=/media/fanou/A1200    les copie tous sur la clé
#   make envoyer-programmes                       les envoie par le câble (fa_link lancé du Terrier)
terrier-programmes: all
	@if [ -d "$(RAMSES)" ] && [ ! -x "$(RAMSES)/build/ramses" ]; then $(MAKE) -C $(RAMSES) build/ramses; fi
	@[ -d $(CRYPTE) ] || $(MAKE) crypte
	sh examples/06_terrier/programmes.sh $(RAMSES)
cle-programmes: terrier-programmes
	@test -n "$(CLE)" -a -d "$(CLE)/Games" || { echo "Clé THEA1200 introuvable : make cle-programmes CLE=/media/..."; exit 1; }
	@for d in build/terrier-cle/*/; do python3 tools/terrier_jeu.py "$$d" --cle "$(CLE)" || exit 1; done
envoyer-programmes: terrier-programmes
	@for d in build/terrier-cle/*/; do python3 tools/terrier_jeu.py "$$d" --cable --port $(FA_PORT) || exit 1; done
# Un jeu WHDLoad (.lha) pour le Terrier : extrait dans ~/amiga/mesjeux/<Nom>/ avec son terrier.txt
#   make terrier-whd LHA="/media/fanou/A1200/Games/Jeux/Damocles_v1.3_0643.lha" [TITRE="Damocles"]
terrier-whd:
	python3 tools/terrier_whd.py "$(LHA)" $(if $(TITRE),--titre "$(TITRE)",)

# Le Terrier dans Amiberry sur le PC (même émulateur que la THEA) : voir tools/amiberry_terrier.sh
#   make amiberry-installer     télécharge l'AppImage x86_64 dans ~/Applications/
#   make amiberry               lance le Terrier (jeux : Games/Terrier de la clé, sinon build/terrier-cle)
#   make amiberry SERIE=1       + port série en TCP : make terrier-envoyer ... FA_PORT=socket://localhost:1234
amiberry-installer:
	@mkdir -p $(HOME)/Applications
	cd $(HOME)/Applications && gh release download -R BlitterStudio/amiberry -p '*x86_64.AppImage' --clobber
	chmod +x $(HOME)/Applications/Amiberry*x86_64.AppImage
	@ls -l $(HOME)/Applications/Amiberry*x86_64.AppImage
amiberry: terrier-hdf
	@[ -d build/terrier-cle ] || $(MAKE) terrier-programmes
	SERIE=$(SERIE) bash tools/amiberry_terrier.sh

# Le Terrier sur NanoMig (Tang Nano 20K) : tout dans un disque dur dh0.hdf (voir tools/terrier_nanomig.sh)
#   make terrier-nanomig CLE=/media/fanou/A1200    reprend tous les jeux de Games/Terrier de la clé
#   make terrier-nanomig                           sinon Ramsès, la Crypte et les exemples
#   make nanomig-ajouter JEU=~/amiga/mesjeux/OutRun
#   make nanomig-sd SD=/media/fanou/XXXX           copie dist/dh0.hdf à la racine de la carte SD
NANO_TAILLE ?= 256M
PLUS ?= examples/06_terrier/nanomig/Workbench
WB ?= $(HOME)/amiga/thea/wb-nano.hdf
terrier-nanomig: all
	@[ -d build/terrier-cle ] || $(MAKE) terrier-programmes
	CLE="$(CLE)" JEUX="$(JEUX)" PLUS="$(PLUS)" WB="$(WB)" RAMSES=$(RAMSES) NANO_TAILLE=$(NANO_TAILLE) bash tools/terrier_nanomig.sh
nanomig-ajouter:
	bash tools/terrier_nanomig.sh ajouter "$(JEU)"
nanomig-sd:
	bash tools/terrier_nanomig.sh sd "$(SD)"

# Ranger Games/ de la clé (voir tools/ranger_cle.sh) : d'abord voir, puis faire
#   make ranger-cle CLE=/media/fanou/A1200          montre ce qui serait déplacé
#   make ranger-cle CLE=/media/fanou/A1200 OUI=1    déplace (rien n'est effacé)
ranger-cle:
	bash tools/ranger_cle.sh "$(CLE)" $(if $(OUI),oui,)

# Exemple 07 : La Crypte, rangée dans build/LaCrypte/ prête pour le Terrier :
#   make crypte              le dossier (programme, images converties, police, son, terrier.txt, vignette)
#   make crypte-images       redessine images/*.png avec salles.py (écrase tes retouches !)
#   puis : make terrier-ajouter JEU=build/LaCrypte CLE=/media/...  ou  make terrier-envoyer JEU=build/LaCrypte
# Les images : examples/07_crypte/images/salleN.png, 320 x 176, à redessiner librement.
# Le son : examples/07_crypte/son/ambiance.mp3 (ou .wav, .ogg), converti en crypte.mod.
CRYPTE = build/LaCrypte
CRYPTE_SON = $(firstword $(wildcard examples/07_crypte/son/ambiance.*))
crypte: build/07_crypte/crypte
	rm -rf $(CRYPTE) && mkdir -p $(CRYPTE)
	cp build/07_crypte/crypte data/police.faf examples/07_crypte/terrier.txt $(CRYPTE)/
	@for f in examples/07_crypte/images/salle*.png; do \
	  n=$$(basename $$f .png); \
	  python3 -W ignore tools/fa_conv.py $$f -o $(CRYPTE)/$$n.fai --couleurs 128 >/dev/null || exit 1; \
	  echo "  $$n.fai"; done
	python3 -c "from PIL import Image; Image.open('examples/07_crypte/images/salle2.png').crop((0,0,320,178)).resize((144,80),Image.LANCZOS).save('$(CRYPTE)/vignette.png')"
	@if [ -n "$(CRYPTE_SON)" ]; then python3 tools/ambiance_mod.py "$(CRYPTE_SON)" $(CRYPTE)/crypte.mod; \
	 else echo "  (pas de son : mets un fichier dans examples/07_crypte/son/ambiance.mp3)"; fi
	@echo "$(CRYPTE)/ prêt : make terrier-ajouter JEU=$(CRYPTE) CLE=/media/..."
crypte-images:
	python3 examples/07_crypte/salles.py examples/07_crypte/images

run: adf
	fs-uae exemples.fs-uae

# Profil THEA1200 : même ROM et même Workbench que la vraie machine, la tour en DEV:.
# Le Workbench exécute DEV:lancer-thea au démarrage (voir tools/installer-thea.sh).
THEA    ?= $(HOME)/amiga/thea
# DEV: = le dossier donné au profil par installer-thea.sh (ligne hard_drive_2)
DEV_TOUR = $(shell sed -n 's/^hard_drive_2 = //p' $(THEA)/thea-dev.fs-uae 2>/dev/null)
DEV_REL  = $(patsubst $(DEV_TOUR)/%,%,$(CURDIR))
run-thea: all
	@test -f $(THEA)/thea-dev.fs-uae || { echo "Profil THEA1200 absent : bash tools/installer-thea.sh /chemin/A1200_tar.gz"; exit 1; }
	@test "$(DEV_REL)" != "$(CURDIR)" || { echo "Ce projet ($(CURDIR)) n'est pas dans le dossier DEV: du profil ($(DEV_TOUR))."; echo "Déplacez-le dans $(DEV_TOUR), ou relancez installer-thea.sh avec TRV=<dossier parent>."; exit 1; }
	cp $(DONNEES) build/$(dir $(EXEMPLE))
	printf '; produit par make run-thea (FanouAGA)\nWait 15\nCD DEV:$(DEV_REL)/build/$(dir $(EXEMPLE))\n$(notdir $(EXEMPLE))\n' > $(DEV_TOUR)/lancer-thea
	fs-uae $(THEA)/thea-dev.fs-uae

# Envoi par le câble série à fa_link qui tourne sur la THEA1200 (tools/fa_send.py).
FA_PORT ?= /dev/ttyUSB0
send: all
	python3 tools/fa_send.py --port $(FA_PORT) --fichier build/$(EXEMPLE)=RAM:fa/$(notdir $(EXEMPLE)) \
		$(foreach f,$(DONNEES),--fichier $(f)=RAM:fa/$(notdir $(f))) --lancer RAM:fa $(notdir $(EXEMPLE))

sons:
	python3 tools/demo_son.py

clean:
	rm -rf dist
	rm -rf build lib

# fa_link 1.4 : écrire une image de disquette dans un lecteur de l'Amiga (DF1: par défaut),
# par exemple une disquette .adf du dossier Games de la clé de la THEA1200 :
#   make send-adf [ADF_ENVOI=autre.adf] [FA_UNITE=0]   (par défaut : la disquette des exemples)
FA_UNITE ?= 1
ADF_ENVOI ?= $(ADF)
send-adf:
	python3 tools/fa_send.py --port $(FA_PORT) --adf $(ADF_ENVOI) --unite $(FA_UNITE)

# Déposer un fichier dans Games/ de la clé, par le disque GAMES: de fa_link.cfg :
#   make send-games FICHIER=dist/MonJeu.lha
send-games:
	@test -n "$(FICHIER)" || { echo "make send-games FICHIER=chemin/du/fichier"; exit 1; }
	python3 tools/fa_send.py --port $(FA_PORT) --fichier $(FICHIER)=GAMES:$(notdir $(FICHIER))

.PHONY: send-games send-adf all adf link-adf serie-adf cle-thea run run-thea send sons clean terrier-nanomig nanomig-ajouter nanomig-sd terrier-cfg

# Archive de la version pour la Release GitHub : en-têtes, bibliothèque, ADF des exemples.
VERSION := $(shell cat VERSION)
dist: adf
	rm -rf dist && mkdir -p dist/FanouAGA-$(VERSION)
	cp -r include lib LICENSE README.md CHANGELOG.md dist/FanouAGA-$(VERSION)/
	cp $(ADF) dist/FanouAGA-$(VERSION)-exemples.adf
	cd dist && zip -qr FanouAGA-$(VERSION).zip FanouAGA-$(VERSION) && rm -rf FanouAGA-$(VERSION)
	@echo "dist/ : $$(ls dist)"

.PHONY: dist

# ---------------------------------------------------------------------------------------------
# La Console de Fanou (examples/09_console) : un carrousel DANS l'Amiga, avant le Workbench,
# sur une copie du disque système de ta THEA. Tout sort dans $(CONSOLE) (jamais sur GitHub).
#   make console LHA=~/amiga/jeux-whdload DOSSIERS=~/amiga/console/mes-dossiers \
#                AMIGASTUDIO="~/amiga/trv/MeurtreAuLouvreAGA" JAQUETTES=~/amiga/console/jaquettes
#   make console-amiberry          (Amiberry, A1200 comme la THEA : le conseillé, pointeur visible en RTG)
#   make console-amiberry-muscle   (Amiberry, 68040 et 128 Mo)
#   make console-lancer            (FS-UAE, A1200 comme la THEA ; WB_NATIF=1 pour voir le pointeur)
#   make console-muscle            (FS-UAE, 68040 JIT + RTG)
# Sans DOSSIERS, nos programmes (La Crypte, Hello...) sont pris dans build/console-programmes.
CONSOLE ?= $(HOME)/amiga/console
console: build/09_console/carrousel build/09_console/retour crypte build/05_hello/hello
	@rm -rf build/console-programmes; mkdir -p build/console-programmes/Hello
	cp -r $(CRYPTE) build/console-programmes/Crypte
	cp build/05_hello/hello data/police.faf examples/06_terrier/programmes/Hello/terrier.txt \
	   examples/06_terrier/programmes/Hello/vignette.png build/console-programmes/Hello/
	python3 examples/09_console/console.py --systeme $(THEA)/thea1200_system.hdf --kickstart $(THEA)/kick40068.A1200 \
	   --dossiers build/console-programmes $(if $(DOSSIERS),--dossiers $(DOSSIERS)) $(if $(LHA),--lha $(LHA)) \
	   $(foreach p,$(AMIGASTUDIO),--amigastudio $(p)) $(if $(JAQUETTES),--jaquettes $(JAQUETTES)) $(if $(WB_NATIF),--wb-natif) --sortie $(CONSOLE)
# Amiberry (Flatpak com.blitterstudio.amiberry, ou la commande amiberry) : le conseillé
AMIBERRY ?= $(shell command -v amiberry 2>/dev/null || echo flatpak run com.blitterstudio.amiberry)
console-amiberry:
	@test -f $(CONSOLE)/Console-A1200.uae || { echo "Pas de Console dans $(CONSOLE) : fais d'abord make console"; exit 1; }
	$(AMIBERRY) --config $(CONSOLE)/Console-A1200.uae -G
console-amiberry-muscle:
	@test -f $(CONSOLE)/Console-Muscle.uae || { echo "Pas de Console dans $(CONSOLE) : fais d'abord make console"; exit 1; }
	$(AMIBERRY) --config $(CONSOLE)/Console-Muscle.uae -G
console-lancer:
	@test -f $(CONSOLE)/Console-A1200.fs-uae || { echo "Pas de Console dans $(CONSOLE) : fais d'abord make console"; exit 1; }
	fs-uae $(CONSOLE)/Console-A1200.fs-uae
console-muscle:
	@test -f $(CONSOLE)/Console-Muscle.fs-uae || { echo "Pas de Console dans $(CONSOLE) : fais d'abord make console"; exit 1; }
	fs-uae $(CONSOLE)/Console-Muscle.fs-uae
.PHONY: console console-lancer console-muscle console-amiberry console-amiberry-muscle
