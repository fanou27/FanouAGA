# FanouAGA - Makefile (tour Linux : vbcc, vasm, vlink, NDK 3.2, amitools, FS-UAE)
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT, voir LICENSE.
#
#   make            la bibliothèque lib/fanouaga.lib et les exemples
#   make adf        la disquette build/fanouaga-exemples.adf (exemples, démarrage auto)
#   make run        lance l'exemple 00 dans FS-UAE (profil A1200)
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

MODULES = fa_sys fa_mem fa_time fa_input
ASMS    = fa_sys_asm fa_input_asm
OBJS    = $(MODULES:%=build/obj/%.o) $(ASMS:%=build/obj/%.o)
LIB     = lib/fanouaga.lib

EXEMPLES = 00_fondations/fondations

all: $(LIB) $(EXEMPLES:%=build/%)

build/obj/%.o: src/%.c include/*.h | build/obj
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

ADF = build/fanouaga-exemples.adf
adf: all
	rm -f $(ADF)
	xdftool $(ADF) create + format "FanouAGA" + boot install
	xdftool $(ADF) makedir s
	xdftool $(ADF) write examples/00_fondations/startup-sequence s/startup-sequence
	xdftool $(ADF) write build/00_fondations/fondations fondations

run: adf
	cd examples/00_fondations && fs-uae fondations.fs-uae

clean:
	rm -rf dist
	rm -rf build lib

.PHONY: all adf run clean

# Archive de la version pour la Release GitHub : en-têtes, bibliothèque, ADF des exemples.
VERSION := $(shell cat VERSION)
dist: adf
	rm -rf dist && mkdir -p dist/FanouAGA-$(VERSION)
	cp -r include lib LICENSE README.md CHANGELOG.md dist/FanouAGA-$(VERSION)/
	cp $(ADF) dist/FanouAGA-$(VERSION)-exemples.adf
	cd dist && zip -qr FanouAGA-$(VERSION).zip FanouAGA-$(VERSION) && rm -rf FanouAGA-$(VERSION)
	@echo "dist/ : $$(ls dist)"

.PHONY: dist
