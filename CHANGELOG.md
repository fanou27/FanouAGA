# Historique de FanouAGA

## 0.1.0 (20 décembre 2026) - étape 0 : les fondations

- Arborescence, Makefile (bibliothèque `lib/fanouaga.lib`, exemples, disquette ADF, lancement FS-UAE), tâches VS Code.
- `fa_sys` : détection AGA (Lisa) et PAL, prise de contrôle complète (système, interruptions, DMA, vecteurs
  via le VBR), interruption de trame avec fonction du jeu, liste copper, retour intact au système.
- `fa_mem` : allocation chip ou quelconque, alignée sur 8 octets, libérée d'un coup.
- `fa_time` : compteur de trames, attente de la trame, position du faisceau.
- `fa_input` : clavier par l'interruption du CIA-A (touches enfoncées et appuis), bouton gauche de la souris.
- Exemple 00 : fond qui change de teinte à chaque trame, barre copper, Échap rend la main.
- Testé dans FS-UAE 3.1.66 (A1200, ROM AROS) : 1 106 trames en 22 s, retour au Shell, clavier du système intact.
