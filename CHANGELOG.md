# Historique de FanouAGA

## 0.25.0 (31 décembre 2026) - La Console de Fanou (étape 1 : dans l'émulateur)

- `examples/09_console` : **le carrousel**, un Terrier en édition console. Il vit DANS l'Amiga, lancé par
  `S:User-Startup` avant `LoadWB` : le même disque démarrera sous FS-UAE ou Amiberry, sur la THEA, NanoMig ou MiSTer.
  - une grande jaquette (192 x 120, 128 couleurs) au milieu, les voisins de chaque côté, les rubriques en haut
    (Jeux, Mes jeux, Démos, Outils, Système) ; gauche / droite : le jeu, haut / bas : la rubrique, Tir : jouer ;
  - lit les mêmes `terrier.txt` que Le Terrier (+ `rubrique=`, `action=workbench|redemarrer`), dans `JEUX:`,
    `SYS:Console/Jeux` et `TERRIER:` ; `propre=oui` redémarre l'Amiga avant le jeu et y revient ensuite ;
  - « Workbench » arrête le carrousel : la Startup-Sequence continue et ouvre le bureau.
- `examples/09_console/console.py` (et `make console`) fabrique, à partir de TON disque système de la THEA :
  `Console-Systeme.hdf` (une copie avec le carrousel), `Console-Jeux.hdf` (tes jeux WHDLoad .lha, des dossiers
  prêts, tes projets AmigaStudio compilés), les jaquettes (ta PNG, l'écran titre du projet, ou une carte au nom du
  jeu), et les réglages Amiberry (conseillé : il montre le pointeur sur le Workbench RTG) et FS-UAE. Rien de cela ne
  va sur GitHub.
- Le Workbench et les jeux WHDLoad démarrent après un redémarrage, sur un Amiga neuf ; l'icône « La Console »
  (le coyote, `examples/09_console/retour.c`) sur le bureau ramène au carrousel.

## 0.24.0 (29 décembre 2026) - Défilement vertical du décor

- `fa_dpf` en mode fixe : nouveau champ `pf2_hauteur` dans `fa_dpf_conf`. Un PF2 plus haut que l'écran
  défile VERTICALEMENT par le matériel : `fa_scroll_set(0, y)` le montre à partir de sa ligne y (seuls
  les pointeurs des plans changent, rien n'est redessiné). Sert au modèle shoot-vertical d'AmigaStudio.
  Les anciens programmes ne changent pas (le champ vaut 0).
- `fa_mouse_move(&dx, &dy)` : le déplacement de la souris depuis l'appel d'avant (compteurs de JOY0DAT),
  pour les jeux au curseur (modèles aventure et enquête d'AmigaStudio).

## 0.23.1 (29 décembre 2026) - En-têtes documentés pour l'aide d'AmigaStudio

- Chaque fonction des en-têtes a maintenant son commentaire (21 ajoutés) : l'aide en ligne et
  l'auto-complétion d'AmigaStudio 0.5 les lisent directement.
- `fa_map.h` : l'`#include "fa_sprite.h"` remonte en haut du fichier.
## 0.23.0 (29 décembre 2026) - Décors en tuiles et images de sprites

- `fa_map` (`include/fa_map.h`) : les décors FAMP faits par l'éditeur de décors d'AmigaStudio.
  `fa_map_load` (tuiles en chip), `fa_map_draw` (la carte vue depuis une tuile, au blitter),
  `fa_map_tile`, `fa_map_get`, `fa_map_set`, `fa_map_flags` (drapeaux sous un pixel :
  `FA_TUILE_SOLIDE`, `FA_TUILE_DANGER`, `FA_TUILE_ECHELLE`, `FA_TUILE_PLATE`). Les tuiles peuvent avoir
  moins de plans que l'écran (les plans du dessus sont mis à zéro).
- `fa_sprset` : les images de sprites matériels FASP (éditeur de sprites d'AmigaStudio).
  `fa_sprset_load`, `fa_sprset_prepare` (avant fa_init : les images au format de la paire),
  `fa_sprset_show` (une copie, seulement si l'image change).
- Vérifié dans FS-UAE avec la démo du modèle « editeurs » d'AmigaStudio.
## 0.22.0 (29 décembre 2026) - L'écran de démarrage dans le décor du Terrier

- `fa_splash()` : sur un écran de 6 plans ou plus (320 de large au moins), l'écran de démarrage est le
  décor du Terrier : nuit du désert, lune, le coyote de Fanou sur son rocher, le badge de Fanou et
  « Jeu développé avec AmigaStudio By Fanou ». 64 couleurs, 6 plans compressés en ByteRun1 (30 Ko au lieu
  de 60) dans `src/fa_splash_scene.h`, fabriqué par `tools/splash/fa_splash_scene.py`.
- Sur 4 ou 5 plans, l'ancien badge dessiné reste.
- Vérifié dans FS-UAE avec le casse-brique d'AmigaStudio (8 plans).
## 0.21.0 (29 décembre 2026) - fa_splash : l'écran de démarrage d'AmigaStudio

- Nouveau module `fa_splash` (`include/fa_splash.h`, `src/fa_splash.c`) : trois secondes, le coyote dans son
  badge bleu nuit cerclé d'orange, « Jeu développé avec AmigaStudio By Fanou ». A, Espace ou Entrée
  l'abrègent. À appeler après `fa_screen_open()` et `fa_init()` (au moins 4 plans) ; au retour, les deux
  tampons sont effacés et la palette est au noir.
- Les dessins (coyote et textes en 1 bit, DejaVu Sans) sont dans `src/fa_splash_img.h`, refait par
  `tools/splash/fa_splash_gen.py` : rien à charger depuis le disque.
- Premier utilisateur : le projet de départ d'AmigaStudio (casse-brique).

## 0.20.0 (28 décembre 2026) - fa_vec : les plis des vêtements, l'ombre au sol

- Les **plis** (l'ombre des vêtements, comme dans Kawagiri) : une partie marquée 0x80 se pose sur la partie
  d'avant et ne touche que les plans où les deux couleurs diffèrent. Avec des tons clair / sombre qui ne
  diffèrent que d'un bit (2-3, 4-5, 6-7), un pli = un seul blit. La 2e figure prend les couleurs 9 à 15
  (mêmes bits que 1 à 7, plus le plan 3 « silhouette »).
- `fa_vec_plis` : 0 pour ne pas dessiner les plis (environ 15 % plus rapide, pour un A1200 sans fast).
- L'effacement des sprites se fait au processeur (32 bits par accès), seulement sur les lignes touchées.
- Les parties vont par lots de 8 : toutes les arêtes, puis tous les blits.
- Mesures (FS-UAE) : avec 8 Mo de fast, une figure par trame avec ses plis, ~255 lignes : 50 Hz ; A1200 de
  base (2 Mo chip seulement), les deux figures sans plis à chaque image : ~570 lignes, 25 images/s.

## 0.19.0 (28 décembre 2026) - fa_vec : des personnages en vecteurs, remplis au blitter

- Nouveau module `fa_vec` (`include/fa_vec.h`, `src/fa_vec.c`, `asm/fa_vec_asm.s`) : un personnage n'existe
  pas en image, seulement en contours. Une pose = des parties (polygones convexes d'une couleur) dans l'ordre
  du dessin. Le 68020 trace les arêtes (un point par ligne, BFCHG), le blitter remplit (mode descendant,
  remplissage inclusif) puis pose la partie dans les 4 plans d'une « figure » : deux paires de sprites
  attachés côte à côte (128 pixels de large, 15 couleurs). Le décor n'est jamais redessiné.
- Fichier FAV1 : palette (7 couleurs par figure), animations (une pose par trame à 50 Hz, drapeau « le coup
  frappe »), poses avec boîtes de corps et de coup. Outil : `tools/kumite_vec.py` de KumiteAGA.
- `fa_vec_load`, `fa_vec_anim`, `fa_vec_boxes`, `fa_vec_fig_alloc` (paires 0-1 ou 2-3), `fa_vec_palette`,
  `fa_vec_draw` (miroir), `fa_vec_place`, `fa_vec_show` (double tampon), `fa_vec_move`, `fa_vec_hide`.
- Optimisé pour l'A1200 de base (2 Mo chip, pas de fast) : arêtes et blits en assembleur, pas
  d'interruption pendant les petits blits, effacement des seules lignes touchées, plan 3 « silhouette »
  calculé une fois. Mesure : ~260 lignes par figure, soit 50 Hz si l'on redessine une figure par trame
  à tour de rôle (chaque personnage à 25 images/s).

## 0.18.0 (28 décembre 2026) - fa_net : les jeux par le réseau

- Nouveau programme Amiga `fa_net` (tools/amiga/fa_net.c) : reçoit des fichiers de la tour
  par TCP (bsdsocket.library : `bsdsocket_emu=true` dans Amiberry, Roadshow, AmiTCP...).
  Protocole FANET1, port 6800 ; adresse dans `PROGDIR:fa_net.cfg` ou en argument.
  Seuls les fichiers changés passent (taille + CRC32), les dossiers sont créés, rien n'est effacé.
- Nouveau serveur `tools/fa_netserve.py` (`--fichier`, `--dossier`, `--terrier`, `--toujours`) ;
  il n'envoie jamais de `*.sco` / `*.sav` : les scores et parties restent sur l'Amiga.
- `make terrier-reseau JEU=...` sert un jeu du Terrier ; `make terrier-fa_net` fabrique
  l'entrée « fa_net (réseau) » du Terrier (vignette, fa_net.cfg avec l'adresse de la tour).
- Testé dans FS-UAE (bsdsocket) et, pour la pile réseau, sur la THEA1200 (Pandory1200 + RTL8153).

## 0.17.2 (27 décembre 2026) - Les scores ne sont plus effacés à la mise à jour d'un jeu

- `make terrier-cle` (via `terrier_jeu.py`) remplaçait tout le dossier du jeu sur la clé :
  les meilleurs scores écrits par le jeu (`*.sco`) disparaissaient. Ils sont maintenant
  recopiés dans la nouvelle version (et les parties `*.sav`).
- NanoMig : `make nanomig-ajouter` garde les scores déjà dans `dist/dh0.hdf`, et
  `make nanomig-sd` reprend ceux de la carte SD (écrits sur la Nano / la 60K) avant d'y
  copier la nouvelle image. Nouvel outil `tools/garder_sauvegardes.py`.
- Par le câble (`make terrier-envoyer`), rien n'était effacé : pas de changement.

## 0.17.1 (27 décembre 2026) - Pause système

- `fa_sys_pause()` / `fa_sys_resume()` : rendre la main au système un instant pour écrire un
  fichier (les meilleurs scores d'un jeu) sans tout fermer. Écran vide (gris) et son coupé pendant
  la pause ; ensuite, remontrer l'écran et relancer la musique.

## 0.17.0 (27 décembre 2026) - Deux modes d'écran dans la même partie

- `fa_dpf_open2(a, b)` : ouvre le double champ de jeu en DEUX modes (par exemple a = décor
  fixe, b = défilement en bandes), et `fa_dpf_mode(k)` passe de l'un à l'autre à la trame.
  PF1 est commun aux deux modes (384 pixels, premier pixel visible en x = 64) : le jeu ne
  change rien à ses coordonnées. PF2 : une seule mémoire, de la taille du plus grand mode.
  La palette, les pointeurs des sprites et leur banque suivent le mode montré.
- Les bandes de palette (`pal_lignes` : 15 couleurs de PF2 toutes les N lignes) marchent
  maintenant aussi en mode défilement.
- `fa_spmux_channels(2 ou 4)` : le multiplexeur de sprites peut se limiter à la 1re paire
  (en mode défilement, la paire 3 n'apparaît pas).
- `fa_dpf_open` (un seul mode) est inchangé.

## 0.16.2 (26 décembre 2026) - Écran titre sur la THEA

- `fa_ham8_show()` allume le DMA des plans et des sprites (`fa_init` les coupe) : le premier
  affichage restait noir dans FS-UAE, ou montrait n'importe quoi.
- `fa_ham8_show()` et `fa_dpf_show()` changent de liste copper à la trame (`fa_wait_vbl`).
- `fa_ham8` affiche aussi une image **256 couleurs indexées** (8 plans, sans HAM) dès que
  l'image a plus de 64 couleurs ; `tools/fa_ham8.py --indexe` la fabrique (tramage
  Floyd-Steinberg). L'émulateur de la THEA1200 ne lit pas les bits de contrôle HAM8 au même
  endroit que FS-UAE (image « psychédélique ») : pour une image qui doit marcher partout,
  prendre le 256 couleurs.

## 0.16.1 (26 décembre 2026) - La mémoire fast du Terrier

- `make terrier-cfg CLE=...` vérifie aussi que `Games/Terrier.cfg` donne 8 Mo de mémoire fast
  (`fastmem_size=8`, avec `chipmem_size=4` = 2 Mo de chip) et le répare sinon. La THEA réécrit
  ce fichier si on ouvre « Réglages du jeu » pendant Le Terrier.

## 0.16.0 (26 décembre 2026) - HAM8 et BOBs en série

- **`fa_ham8`** (nouveau) : une image HAM8 plein écran (262 144 couleurs à la fois), avec sa
  propre liste copper : `fa_ham8_open(image)` avant `fa_init`, `fa_ham8_show()`,
  `fa_ham8_level(0..256)` pour les fondus ; `fa_dpf_show()` ou `fa_screen_show()` pour revenir.
- **`tools/fa_ham8.py`** (nouveau) : une image PNG en HAM8 (FAIM 8 plans, 64 couleurs de base,
  meilleur des 67 choix par pixel avec diffusion d'erreur).
- **`fa_bobs_draw_list`** : toute une liste de BOBs préparée en assembleur (découpage, adresses,
  décalage) ; la file du blitter devient un simple tableau de l'image, vidé par `fa_bobs_begin`.
  `fa_bobs_draw` passe par le même chemin.
- `FA_BOBS_MAX` : 48 -> 64 objets par image.

## 0.15.0 (25 décembre 2026) - Plus vite sur un A1200 sans mémoire fast

Sans mémoire fast, le processeur lit son code en mémoire chip, derrière l'affichage et le
blitter : une boucle en C qui appelle une fonction par objet ne tient pas dans le cache
d'instructions du 68020 (256 octets) et se relit à chaque tour. Les boucles chaudes passent
donc en assembleur, une liste d'objets par appel.

- **`fa_spmux_list`** (asm/fa_spmux_asm.s) : toute la liste des sprites multiplexés d'un coup
  (`fa_spobj` : image, x, y, h ; `ok` au retour). **`fa_spmux_init2(p0, p1, n)`** : deux paires,
  4 canaux, 4 objets sur les mêmes lignes (paire 3 : couleurs 253 à 255).
- **`fa_mini_draw_list`** (asm) : toute une liste de petits objets (`fa_minobj`).
- **`fa_stars_draw`** : la boucle (effacer, avancer, dessiner) en assembleur, 2 fois plus vite.
- **`fa_boxes_first`** (nouveau, asm/fa_boxes_asm.s) : chaque tir contre toutes les boîtes des
  ennemis ; seuls les tirs qui touchent vraiment quelque chose reviennent au C.
- **`fa_bobs` : une file et l'interruption du blitter.** `fa_bobs_draw` n'attend plus : il ajoute
  le blit à une file, et l'interruption de fin de blit lance le suivant. Le processeur continue
  son travail pendant que le blitter dessine (gain net avec de la mémoire fast). `fa_blit_wait()`
  attend que la file soit vide : à appeler avant de dessiner au processeur là où des BOBs
  viennent d'être posés (c'était déjà la règle).
- **BLTPRI coupé** : le blitter laisse un accès sur quatre au processeur.

## 0.14.0 (25 décembre 2026) - Le décor fixe en ~270 couleurs

- **`fa_dpf` mode fixe** (`conf.fixe = 1`) : le décor (PF2) ne défile plus ; seules les étoiles
  et les objets bougent. L'image est lue en 64 bits (FMODE 0x000F : plans et sprites 64 bits),
  PF1 fait 384 pixels avec une marge cachée de 64 (`FA_DPF_MARGE_FIXE`), PF2 320 pixels.
- **Palettes par bande** (`conf.pal_lignes`) : toutes les *n* lignes, le copper recharge les
  15 couleurs du décor (COLOR17 à 31, dans le retour de ligne : `fa_cop_wait_x`). Avec des
  bandes de 12 lignes, un décor de 216 lignes montre 18 x 15 = 270 couleurs, sous un PF1 et
  des sprites intacts. API : `fa_dpf_band_color(bande, i, rgb)`, `fa_dpf_bands()`.
- **`fa_cop_wait_x(c, ligne, x)`** : attente du copper sur une ligne et une colonne.
- Pourquoi pas HAM8 : HAM8 occupe les 8 plans d'un seul champ (pas de double champ) et chaque
  pixel dépend de son voisin de gauche : un objet qui bouge par-dessus laisse des franges. Il
  reste parfait pour une image fixe plein écran (écran titre).

## 0.13.0 (25 décembre 2026) - Les sprites multiplexés

- **`fa_spmux`** (nouveau) : beaucoup de petits objets sur les 2 sprites d'une paire, non attachés
  (3 couleurs chacun) : après les lignes d'un objet, de nouveaux mots de contrôle replacent le
  sprite plus bas. 2 objets au plus sur les mêmes lignes, autant qu'on veut l'un sous l'autre ;
  listes en double tampon, données au copper pour la trame suivante. Rien à dessiner ni à
  effacer dans l'écran : idéal pour les balles d'un shoot'em up. API : `fa_spmux_init`,
  `fa_spmux_begin`, `fa_spmux_add` (y croissants ; rend 0 si aucun sprite n'est libre),
  `fa_spmux_end`. Couleurs : banque + 4n + 1 à 3 (paire 2 : 249 à 251).

## 0.12.0 (25 décembre 2026) - Les BOBs d'un shoot'em up

- **`fa_bobs`** (nouveau) : les objets animés d'un jeu (ennemis, explosions, capsules), dessinés au
  blitter par découpe au masque et effacés par rectangles, une liste par tampon. Zone de
  découpe (`fa_bobs_clip`) en haut, en bas, à droite, et à gauche (au plus 15 pixels perdus, à
  cacher dans la marge de `fa_dpf`). API : `fa_bobs_clip`, `fa_bobs_begin`, `fa_bobs_draw`,
  `fa_bobs_forget`.
- **`fa_blit_clear_rect`** : efface un rectangle aligné sur 16 pixels, tous les plans (canal D).
- Ordre à respecter avec `fa_mini` et `fa_stars` (processeur) : effacer (`fa_mini_begin`,
  `fa_bobs_begin`), `fa_blit_wait`, étoiles, BOBs, `fa_blit_wait`, puis les `fa_mini_draw`.

## 0.11.0 (25 décembre 2026) - Les petits objets d'un shoot'em up

- **`fa_mini`** (nouveau) : petits objets (tirs, capsules, éclats) dessinés au processeur, sans
  le blitter. Chaque image est préparée au chargement dans ses 8 décalages, avec son masque ;
  le dessin fait un OU et l'effacement un ET, **seulement sur les plans dont l'image se sert**.
  Chaque tampon garde sa liste d'objets et l'efface d'un appel (`fa_mini_begin`).
  API : `fa_mini_new`, `fa_miniset_load` (fichier FAMI), `fa_mini_clip`, `fa_mini_begin`,
  `fa_mini_draw`, `fa_mini_forget`. Boucles en assembleur 68020 (`asm/fa_mini_asm.s`).
- Mesures (FS-UAE cycle exact, A1200 + mémoire Fast, sous 8 plans en double playfield) : un tir
  d'une couleur (un seul plan) coûte environ 2,5 lignes d'écran, dessin et effacement compris.
  Sous 8 plans, l'affichage prend presque tous les accès à la mémoire chip : choisir des
  couleurs qui partagent peu de plans compte plus que tout le reste.
- Les boucles en C de vbcc étaient environ 2 fois plus lentes que l'assembleur pour ce travail.

## 0.10.0 (25 décembre 2026) - Le double playfield pour les shoot'em up

- **`fa_dpf`** (nouveau) : écran AGA en *double playfield*. Derrière (PF2), un grand décor de
  16 couleurs (couleurs 16 à 31) qui défile en matériel : défilement fin au **1/4 de pixel**
  (BPLCON1 AGA), jusqu'à **8 bandes de parallaxe** sans réécrire de pointeurs (le Copper change
  BPL2MOD à la fin d'une bande), décor qui boucle (les 352 dernières colonnes recopient les
  premières). Devant (PF1), 16 couleurs (0 à 15), en double tampon. Un **dégradé de COLOR00**
  ligne par ligne au Copper (`fa_raster_color`).
  API : `fa_dpf_open`, `fa_dpf_show`, `fa_dpf_swap`, `fa_dpf_back`, `fa_dpf_front`, `fa_dpf_pf2`,
  `fa_dpf_buffer`, `fa_scroll_set`, `fa_scroll_get`, `fa_raster_color`.
- **Limite à connaître : 3 paires de sprites (0 à 5) avec `fa_dpf`.** Le défilement fin oblige
  à aller chercher les plans plus tôt (DDFSTRT $28, FMODE $000D) ; le DMA des sprites 6 et 7 est
  alors pris. Essayé dans FS-UAE : avec FMODE 3 et DDFSTRT $18, il ne restait que la paire 0 ;
  avec DDFSTRT $38, toutes les paires, mais un trou à gauche en défilant.
- **`fa_stars`** (nouveau) : champs d'étoiles en 4 couches au plus (128 étoiles), chacune avec
  sa vitesse et ses couleurs ; chaque tampon efface ses propres étoiles ; bande sans étoiles
  (`fa_stars_hole`) pour un message. Écrit pour aller vite : 76 étoiles + défilement = 66 lignes
  d'écran sur un A1200 sans mémoire Fast, 38 avec (au départ : 140 et 79).
- **`fa_pair_size`, `fa_pair_save`, `fa_pair_load`** (`fa_sprite`) : garder les images d'une paire
  de sprites déjà dessinées et les remettre d'un coup, pour animer sans redessiner.
- `examples/08_defilement` : montagnes, collines et sol en 3 bandes de parallaxe, 2 couches
  d'étoiles, dégradé ; le joystick change la vitesse, F1 montre les 4 paires de sprites (test du DMA).
- vbcc 0.9 en -O2 : lire un champ ULONG juste après un champ UBYTE d'une structure, dans une
  boucle, prenait une mauvaise adresse (toutes les étoiles au même endroit). `fa_stars` range donc
  ses données dans des tableaux séparés.

## 0.9.4 (23 décembre 2026) - Les vieux jeux depuis le Terrier

- **`propre=oui`** dans `terrier.txt` : pour un jeu qui prend toute la machine (Turrican), le
  Terrier note le jeu dans `S:Terrier-suivant`, vide le disque (FLUSH + INHIBIT) et redémarre
  l'Amiga ; au démarrage, il lance ce jeu avant d'ouvrir quoi que ce soit. Sans cela, des
  registres AGA gardaient les réglages du Terrier et les sprites de Turrican sortaient noirs.
  Le fichier est effacé avant le lancement : un Reset ramène au Terrier.
- **`quitter=oui`** : pareil, et le Terrier s'arrête ensuite. Sert à l'entrée **Workbench** de la
  Nano : `System:C/Execute wb-depart` fait les Assign vers le disque System: (second disque dur,
  partition renommée WB0) et exécute son Startup-Sequence.
- `fa_quit()` remet aussi BPLCON2, BPLCON3 et BPLCON4 aux valeurs de démarrage de l'AGA, et le
  Terrier les force encore juste avant un jeu `propre=oui` (NanoMig ne les remet pas au redémarrage).
- **NanoMig : le Workbench sur le même disque que le Terrier.** NanoMig ne montait pas le second
  disque dur ; `make terrier-nanomig` copie maintenant le contenu de `WB=` (par défaut
  `~/amiga/thea/wb-nano.hdf`, le Workbench de la THEA sans pilote RTG) dans `Workbench/` de
  `dh0.hdf`, avec l'icône du disque et un tiroir Workbench. L'entrée
  `examples/06_terrier/nanomig/Workbench` (`PLUS=`) le lance : Assign vers `Terrier:Workbench`
  (et `System:`, que demande le fond d'écran), puis son Startup-Sequence.
- `make terrier-nanomig` : s'arrête si la clé `CLE=` est absente (au lieu de prendre d'autres jeux),
  laisse de côté les exemples de la bibliothèque (`SANS=`), image de 256 Mo par défaut.
- Essayé : Turrican (version disque dur corrigée AGA) dans FS-UAE, sur la THEA1200 et sur la Tang
  Nano 20K ; le Workbench lancé depuis le Terrier sur la Nano.

## 0.9.3 (23 décembre 2026) - Le Terrier sur NanoMig (Tang Nano 20K)

- **`make terrier-nanomig`** (`tools/terrier_nanomig.sh`) : le Terrier sur l'Amiga FPGA NanoMig, dans
  un disque dur **`dist/dh0.hdf`** autonome (image RDB, partition DH0 amorçable, FFS de la ROM) : le
  menu, WHDLoad et les Kickstarts de `local/`, et **tous les jeux dans `Jeux/`**, pris dans
  `Games/Terrier` de la clé (`CLE=...`) ou, sinon, dans `build/terrier-cle`. Pas de fa_link ni de
  serial.device (pas de vrai port série sur la Nano).
- **`make nanomig-ajouter JEU=dossier`** ajoute ou remplace un jeu dans l'image ; **`make nanomig-sd
  SD=...`** la copie à la racine de la carte SD (NanoMig monte `dh0.hdf` tout seul).
- `fabriquer.sh` : `PART=1` (image RDB) et `SANS_LINK=1`.
- Essayé : dh0.hdf en IDE dans FS-UAE (A1200, Kickstart 3.1) ; FanouHello et Ramsès sur la vraie
  Tang Nano 20K (NanoMig v0.22 AGA, 2 Mo de chip).
- Doc : `doc/FanouAGA_NanoMig_Tang_Nano_20K.pdf`.

## 0.9.2 (22 décembre 2026) - Les jeux WHDLoad dans le Terrier

- **Jeux WHDLoad** (installés, y compris sur plusieurs disquettes) lancés depuis le Terrier :
  WHDLoad (`local/C/WHDLoad`, whdload.de) et les Kickstarts de la THEA (`local/Devs/Kickstarts/`,
  avec les `.RTB`) vont dans l'image ; le jeu va dans `Games/Terrier/` de la clé.
- Le Terrier crée **ENV: et T:** en RAM: au démarrage (WHDLoad les demande ; la commande Assign
  n'est pas dans la ROM).
- Pour une commande WHDLoad, **le rideau passe derrière** : ses requêtes d'erreur restent visibles.
- **QUITKEY en décimal** (`QUITKEY=89` = F10) : `$59` est pris par le Shell pour une variable et
  WHDLoad s'arrête sans rien dire.
- **`make terrier-whd LHA=...`** (`tools/terrier_whd.py`) : extrait l'archive dans `~/amiga/mesjeux/`,
  trouve le `.slave` et écrit `terrier.txt` ; il ne reste qu'à faire `make terrier-ajouter`.
- Essayé : WHDLoad 20.1 dans FS-UAE (Kickstart 3.0), et **OutRun AGA** sur la vraie THEA1200.
- Doc : `doc/FanouAGA_Le_Terrier_ranger_et_ajouter.pdf`.
- **`make amiberry`** (`tools/amiberry_terrier.sh`) : le Terrier dans Amiberry sur le PC, réglages de la
  THEA (A1200 AGA, 2 Mo chip + 8 Mo fast) en 50 Hz, sans JIT ni fast copper ; `make amiberry-installer`
  télécharge l'AppImage ; `SERIE=1` met le port série de l'Amiga en TCP (1234) et fa_send s'y relie
  (`FA_PORT=socket://localhost:1234`, fa_send ouvre maintenant aussi les adresses `socket://`).

## 0.9.1 (22 décembre 2026) - Le Terrier rangé, fa_link dedans

- **Terrier.hdf ne contient plus que le Terrier et fa_link** (`entrees/fa_link`, avec sa vignette et
  `Devs/serial.device` de ta THEA, jamais publié). Ramsès, La Crypte, Hello et les exemples vont dans
  `Games/Terrier/` de la clé (TERRIER:) : `examples/06_terrier/programmes/`, `make terrier-programmes`,
  `make cle-programmes CLE=...` ou `make envoyer-programmes` (par le câble).
- **fa_link 1.6** : option `TIR`, le bouton de la manette ou le clic gauche le quittent (après un
  relâchement). Dans le Terrier, il s'ouvre dans une fenêtre au premier plan (`fenetre=oui`).
- **Le Terrier relit la liste au retour d'un programme** : un jeu envoyé par fa_link apparaît tout de suite.
  `terrier_jeu.py --cable` envoie désormais vers `TERRIER:` ; Terrier.cfg monte aussi `GAMES:` (Games/).
- **Rangement de la clé** : `make ranger-cle CLE=...` montre, `OUI=1` déplace (rien n'est effacé) vers
  `Games/Jeux/`, `Games/Outils/` (fa_link.adf, fa_serie.adf) et `Games/Archives/` (ce que le Terrier
  remplace). `make cle-thea` pose maintenant fa_link.adf dans `Games/Outils/`.
- **La Crypte : les salles redessinées par Fanou** (vieille pierre, poutres, toiles d'araignée,
  crânes, sarcophage, vitrail), 1338 x 736 réduites en 320 x 176.
- Essayé dans FS-UAE (Kickstart 3.0) : menu, Ramsès depuis TERRIER:, fa_link en fenêtre, retour par Tir,
  un dossier arrivé pendant fa_link apparaît dans la liste.

## 0.9.0 (21-22 décembre 2026) - Le Terrier et La Crypte

- **La Crypte** (`examples/07_crypte`, `make crypte`) : une démo d'exploration, 6 salles en vue
  subjective (PNG 320 x 176, 128 couleurs chacune, palette chargée pendant un fondu), panneau avec
  description, boussole des sorties et inventaire, une clé et une porte (image `salle5o`), un manuscrit.
  Images dessinées par `salles.py` (perspective, pierres, torches, grain) et faites pour être redessinées.
  Ambiance sonore : `tools/ambiance_mod.py` fait d'un mp3 un module de 2 échantillons stéréo qui boucle
  sans fin (position 1 = motif vide B01, fondu à la jonction). `build/LaCrypte/` est prêt pour
  `make terrier-ajouter`. Essayée dans FS-UAE (Kickstart 3.0), lancée depuis TERRIER: : partie complète.
  Doc : `doc/FanouAGA_La_Crypte_pas_a_pas.pdf`.

- **Le Terrier** (`examples/06_terrier`) : un lanceur AGA 256 couleurs. Le coyote de Fanou (pixel art)
  sous la lune du désert à gauche ; à droite la liste, l'aperçu (vignette 144 x 80 en 128 couleurs,
  couleurs 128 à 255, palette changée à chaque choix) et la description. Manette ou clavier ; avant de
  lancer, `fa_quit()` rend tout l'Amiga, puis le menu se rouvre au même endroit (`fa_init()` rappelable).
- Un programme = un dossier `Jeux/<nom>/` avec `terrier.txt` (titre, court, 4 lignes, lancer, ordre)
  et sa vignette. Livrés : Ramsès (si `../ReliquesRamsesAGA` est compilé), FanouHello, les exemples 1 à 4.
  `local/` (jamais publié) est recopié à la racine : ses jeux, WHDLoad, ses Kickstarts.
- `make terrier-hdf` (`dist/Terrier.hdf`, 10 Mo, `TERRIER_TAILLE=`), `make cle-terrier`, `make send-terrier`.
  Essayé dans FS-UAE avec le Kickstart 3.0 : menu, navigation, Ramsès et FanouHello lancés puis retour.
  **Essayé sur la vraie THEA1200** : Terrier.hdf lancé depuis le carrousel, menu, FanouHello, les
  exemples et Ramsès (écran titre, partie) lancés, retour au menu.
- **Le rideau** : un écran système 16 couleurs avec le coyote et « Loading, please wait... » (et le nom
  du programme, converti en latin-1 pour topaz), ouvert derrière le menu ; on le voit pendant les
  lancements au lieu de la fenêtre AmigaDOS (`terrier >NIL:`). Le Terrier garde ses propres ouvertures
  de graphics/intuition (fa_quit() remet celles de FanouAGA à zéro).
- **TERRIER:** : `Terrier.cfg` monte `Games/Terrier/` de la clé (comme GAMES: pour fa_link) ; Le Terrier
  y cherche aussi des programmes, sans requête si le disque manque (`pr_WindowPtr = -1`).
  `tools/terrier_jeu.py`, `make terrier-ajouter JEU=… CLE=…` (clé au PC) et `make terrier-envoyer JEU=…`
  (par le câble) y ajoutent un dossier de jeu, vignette convertie au passage : pas d'image à refaire.

## 0.8.1 (21 décembre 2026) - fa_link 1.5, plus réactif

- **fa_link 1.5** : une seule lecture par trame. `fa_send` termine chaque trame par `$7E` et fa_link lit en
  `SERF_EOFMODE` (lecture terminée par `$7E`) : `serial.device` remplit le tampon et ne réveille fa_link
  qu'à la fin de la trame, quand la tour attend la réponse et que la ligne est muette. Plus de `Delay(1)`
  (1/50 s perdu à chaque trame) ; les délais passent par `timer.device`. Les écritures n'ont pas l'EOFMODE
  (elles s'arrêteraient au premier `$7E`). Un premier essai, une lecture par octet, perdait des octets sur
  la THEA1200 (« trame D incomplete : 241/261 ») : réveiller fa_link à chaque octet pendant que les autres
  arrivent sans pause fait déborder la réception.
- `fa_send` reconnaît fa_link 1.5 dans la réponse à H et n'envoie plus le `$7E` de tête ; avec fa_link 1.4
  il garde les deux (vérifié). Disquette de 29 pistes écrite et vérifiée dans FS-UAE.
- Sur la THEA1200, le fil est déjà à 115 200 bauds (Amiberry en `serial_direct` vers la Pico) : le réglage
  `VITESSE` de fa_link n'y change rien. Le noyau de la THEA ne reconnaît que les ponts USB-série CDC-ACM
  (la Pico) et FTDI : un adaptateur CP2102 ou CH340 branché sur la THEA ne serait pas vu.
- **Mesuré sur la THEA1200** (`make bench`, 60 Ko aléatoires dans RAM:) : 128 octets par trame 4,5 Ko/s
  (2,6 avec la 1.4), 256 : 6,0 (2,1 avec la 1.4), 512 : 7,4, 1024 : **8,3 Ko/s**, plus de 3 fois la 1.4.
  `fa_send` envoie désormais des trames de 1 024 octets (`FA_BLOC`) : paquet WHDLoad de Ramsès (1,4 Mo)
  en 3 min environ, disquette pleine en 2 min. Le câble plafonne vers 11 Ko/s (115 200 bauds, échappement).
- `make bench` (`BLOCS="128 192 256"` par défaut) : un fichier aléatoire neuf pour chaque taille, sinon fa_send
  le trouve « déjà à jour » et ne l'envoie pas.
- Exemple 05 « Fanou Say Hello Amiga » (`make send-hello`, `make send-hello-adf`) et `doc/THEA1200_mini-guide.pdf`.

## 0.8.0 (20 décembre 2026) - pour la version 1.0 des Reliques

- `fa_quit()` puis `fa_init()` à nouveau : les sprites et l'écran oublient la mémoire que `fa_quit()`
  vient de rendre (`fa__spr_oublier`, `fa__screen_oublier`). Un jeu peut rendre la main au système,
  charger d'autres fichiers (un autre niveau, un autre tombeau) et reprendre la machine.
- **La clé USB vue par la THEA1200 : `/tmp/mnt/usb0`** (README de Potion1, de Miłosław Olejnik). `make cle-thea`
  ajoute à `Games/fa_link.cfg` le lecteur DF1: (`Games/ReliquesRamses.adf`, autre fichier : `DF1_THEA=`) et le
  disque `GAMES:` (le dossier Games/, en lecture et écriture). Vérifié sur la THEA : DF1: inscriptible, et
  un fichier envoyé dans `GAMES:` arrive dans Games/ de la clé. Le menu de la THEA ne montre que DF0:.
- `make send-games FICHIER=...` : dépose un fichier dans Games/ par le câble.
- `tools/fa_police.py --seuil` : « : » et « ; » refaits à partir du point (à 8 pixels, le dessin lissé
  en faisait une barre).

## 0.7.1 (20 décembre 2026) - fa_link 1.4 : écrire une disquette par le câble série

- `fa_link` 1.4 sait écrire une image .adf dans un lecteur DF0: à DF3: (trackdisk.device, pistes
  entières en TD_FORMAT, le DOS mis de côté par Inhibit pendant l'écriture) ; au démarrage il liste les
  lecteurs et ce qu'ils contiennent. Sur la THEA1200, la disquette du lecteur est un fichier .adf de la
  clé : il est réécrit sans retirer la clé.
- `fa_send.py --adf IMAGE --unite N` (DF1: par défaut, `FA_UNITE`) : lit d'abord le CRC-32 des 160 pistes
  déjà sur la disquette et n'envoie que celles qui changent, puis fait relire toute la disquette et
  compare son CRC-32 avec l'image. Attend jusqu'à 2 minutes qu'on mette une disquette dans le lecteur.
- `make send-adf` ; `make cle-thea` affiche les chemins de fichiers vus par la THEA1200 (pour `floppy1=`).
- Essai FS-UAE (deux lecteurs, câble série simulé) : la disquette du jeu écrite dans DF1:, vérifiée, et
  le fichier .adf de l'hôte est identique octet pour octet à l'image envoyée (environ 2,2 Ko/s).

## 0.7.0 (20 décembre 2026) - pour l'étape 6 des Reliques

- `fa_bob_draw` écrête maintenant à droite (les mots hors de l'écran ne sont pas copiés) au lieu de
  décaler le BOB vers la gauche : un bloc posé au bord droit d'une salle reste à sa place.
- `fa_mask_from_bob` et `fa_mask_size` : la silhouette d'un BOB posé à l'écran, en `fa_mask` aligné sur
  les mots (pour redessiner un élément de décor composé au blitter devant un personnage).
- `tools/fa_police.py --seuil N` : dessin lissé puis seuil, plus lisible aux petites tailles.

## 0.6.0 (20 décembre 2026) - étape 5 : la musique et les bruitages

- `fa_audio` : modules ProTracker et bruitages avec **ptplayer 6.4** de Frank Wille (domaine public,
  `asm/ptplayer.s`, `asm/ptplayer.LICENSE`) sous l'interruption du timer A du CIA-B : `fa_mod_load/play/stop/
  pause/volume/trigger`, banques de bruitages `fa_sons_load`, `fa_son_play` (voie la moins occupée) et
  `fa_son_play_ex` (voie, priorité). `fa_quit()` arrête le son et rend le vecteur de niveau 6 tout seul.
- `tools/fa_mod.py` : écrire un .mod depuis Python (samples bouclés ou non, patterns, effets) ;
  `tools/fa_sons.py` : banque .fsb (format FASB) depuis des sons calculés ou des WAV, fin silencieuse rognée.
- Exemple 04 (`04_son`) : un petit module calculé (`tools/demo_son.py`) et trois bruitages, au clavier ou au pad ;
  `make send` envoie aussi les données des exemples (police, musique, bruitages).
- Tutoriel : `doc/FanouAGA_etape5_musique_bruitages.pdf`.

## 0.5.1 (20 décembre 2026) - liaison série validée sur la THEA1200

Liaison tour -> THEA1200 testée de bout en bout sur la vraie machine : `make send` envoie le programme
dans RAM: et le lance, environ 2,6 Ko/s (l'exemple 00 en moins de 5 s).

- **Pico 2 : firmware officiel debugprobe** (`debugprobe_on_pico2.uf2`, raspberrypi/debugprobe) à la place
  de `fa_pont`, retiré : il se bloquait quand son tampon d'envoi USB se remplissait (au bout d'environ
  1 000 octets), ce qui faisait perdre des octets vers l'Amiga.
- Amiberry ne relie le port série de l'Amiga à la Pico que si le `.cfg` contient `serial_port=/dev/ttyACM0`
  (avec `serial_direct=true`, indispensable) ; la THEA1200 impose 115 200 bauds sur l'USB.
- `fa_link` 1.3 : sans XON/XOFF ; `CMD_CLEAR` après une trame abîmée ; affiche la cause d'un refus
  (incomplète x/y octets, ou CRC) ; compilé pour 68000.
- Protocole : octets de contrôle ($00-$1F), $7D-$7F et $FF échappés dans les deux sens.
- `fa_send.py` : 115 200 bauds, blocs de 128 octets (le meilleur compromis mesuré : 2,6 Ko/s ; 256 : 2,1 ;
  64 : 1,3), 10 essais d'1 s par trame. Réglages : `FA_VITESSE`, `FA_BLOC`, `FA_ESSAIS`, `FA_ATTENTE`,
  `FA_TRANCHE`/`FA_PAUSE` (espacement, plus lent sur la THEA1200).
- `make link-adf` / `make serie-adf` : disquettes avec `devs/serial.device`, pris dans le système THEA1200
  local (absent de la ROM 3.1 ; jamais publié sur GitHub).
- `make cle-thea` : copie `fa_link.adf` et `fa_serie.adf` avec leur `.cfg` dans `Games/` de la clé, affiche
  la version copiée et éjecte la clé (sans `sync` général).
- Outils de test : `fa_serie` (disquette) + `fa_serie_tour.py`, `cherche-vitesse.py`, `test-pc-pc.sh`.
- Doc : `doc/Liaison_serie_THEA1200.pdf` refaite (principe, code, mise en œuvre des deux côtés).

## 0.5.0 (20 décembre 2026) - étape 4 : sprites, texte, mémoire

- `fa_sprite` : sprites AGA de 64 pixels de large (FMODE = $000F), par paires attachées de 15 couleurs ;
  `fa_pair_alloc/plot/image/clear/move/hide`, banque de couleurs (`fa_spr_bank`, 240-255 par défaut) ;
  pointeurs dans la liste copper de l'écran, sprites devant l'image (BPLCON2 = $0224).
- `fa_text` : polices bitmap proportionnelles FAFT (latin-1, chaînes UTF-8), dans un bitmap ou une paire
  de sprites ; `tools/fa_police.py` les produit depuis une police TrueType (DejaVu Sans par défaut).
- `fa_wb_close()` réessaie pendant 2 s (une fenêtre de Shell peut être en train de se fermer).
- `make link-adf` : disquette de démarrage de fa_link (sans Workbench, toute la chip est libre).
- `make run-thea` lit l'emplacement de DEV: dans le profil (projet rangé dans un sous-dossier : accepté).
- Exemple 03 : quatre paires de sprites, texte avec accents, contrôle de la position (x = 100).

## 0.4.0 (20 décembre 2026) - étape 3 : le moteur isométrique

- `fa_blit` : `fa_mask` (silhouette d'un plan posée sur l'écran), `fa_blit_mask_copy()` (recopie une
  source à travers un masque, dans un rectangle : redessine le décor devant un personnage) et
  `fa_rect_hits_mask()`.

## 0.3.0 (20 décembre 2026) - étape 2 : le blitter et la manette

- `fa_blit` : attente, effacement, copie d'un bitmap ou d'un rectangle aligné sur les mots, BOB avec
  masque (cookie-cut, minterm $CA, décalage au pixel, modulo -2), en une seule opération pour les
  8 plans entrelacés (registres BLTSIZV/BLTSIZH d'Agnus ECS/AGA) ; jeux de BOB au format FABO.
- `fa_screen` : `fa_bitmap_alloc()`, un bitmap de plus au format de l'écran (le fond d'une salle).
- `fa_input` : `fa_pad_read()`, manette CD32 (7 boutons, détection par les bits d'identification) ou
  joystick à deux boutons ; touche F2.
- `fa_time` : `fa_lines_since()`, lignes balayées trames sautées comprises (mesure du temps machine).
- `fa_sys` : le blitter passe avant le processeur sur le bus (BLTPRI).
- Exemple 02 : balles de 32 x 32 en 256 couleurs, nombre réglable, barre de temps machine.
- Liaison série avec la THEA1200 : `tools/amiga/fa_link.c` (récepteur Amiga), `tools/fa_send.py` et
  `make send` (tour), `tools/fa_pont/` (firmware de la Pico 2 : pont USB CDC-ACM <-> UART, source et .uf2),
  `tools/essai-liaison.sh` (essai sans matériel : FS-UAE + socat).
- Testé dans FS-UAE (A1200) : manette CD32 détectée, environ 8 balles de 32 x 32 x 8 plans par trame ;
  liaison série : 7 Ko/s, fichiers déjà à jour sautés (CRC-32), code de retour transmis.

## 0.2.0 (20 décembre 2026) - étape 1 : l'écran AGA

- `fa_screen` : écran 320 x 256 (ou autre) de 1 à 8 plans, plans entrelacés, lecture vidéo 64 bits
  (FMODE = 3, lignes alignées sur 8 octets), double tampon par deux petites listes copper qui sautent
  (COPJMP2) dans une liste commune ; dessin au processeur (`fa_bm_clear`, `plot`, `hline`, `copy`).
- `fa_palette` : palette 24 bits (banques de 32 couleurs, bits forts puis faibles par BPLCON3.LOCT),
  écrite par le copper à partir de la ligne $10 ; niveaux, fondus d'entrée et de sortie, cycle de couleurs.
- `fa_copper` : construction de listes (MOVE, WAIT avec passage de la ligne 255, fin).
- `fa_file` : chargement de fichiers en chip ou en fast, mémoire chip libre, fermeture du Workbench
  (rouvert par `fa_quit()`).
- `fa_image` : images FAIM (palette 24 bits + plans entrelacés), copie dans un écran.
- `fa_input` : lecture du joystick (directions et tir).
- `fa_sys` : les 8 sprites sont désarmés à la prise de contrôle (plus de pointeur figé à l'écran).
- `tools/fa_conv.py` : PNG vers FAIM (réduction à N couleurs, plans entrelacés).
- Exemple 01 : dégradé 24 bits ligne à ligne en 256 couleurs, cadre d'alignement, fondus, cycle de palette.
- `make run EXEMPLE=…` choisit l'exemple lancé ; `make run-thea` attend 15 s que le Workbench soit chargé.
- Testé dans FS-UAE (A1200, AROS) et sur la copie de la THEA1200 : cadre droit sur toute la hauteur.

## 0.1.0 (20 décembre 2026) - étape 0 : les fondations

- Arborescence, Makefile (bibliothèque `lib/fanouaga.lib`, exemples, disquette ADF, lancement FS-UAE), tâches VS Code.
- `fa_sys` : détection AGA (Lisa) et PAL, prise de contrôle complète (système, interruptions, DMA, vecteurs
  via le VBR), interruption de trame avec fonction du jeu, liste copper, retour intact au système.
- `fa_mem` : allocation chip ou quelconque, alignée sur 8 octets, libérée d'un coup.
- `fa_time` : compteur de trames, attente de la trame, position du faisceau.
- `fa_input` : clavier par l'interruption du CIA-A (touches enfoncées et appuis), bouton gauche de la souris.
- Exemple 00 : fond qui change de teinte à chaque trame, barre copper, Échap rend la main.
- `fa_init()` ouvre d'abord un petit écran AGA natif quand le Workbench est sur une carte RTG (THEA1200) :
  le système bascule la sortie vidéo vers le chipset, et la rend à la carte RTG à `fa_quit()`.
- Profil THEA1200 : `tools/installer-thea.sh` (ROM et Workbench de la clé USB dans FS-UAE, la tour en DEV:)
  et `make run-thea`, qui lance le programme tout seul au démarrage du Workbench.
- Exemple 00 : WAIT en ligne $1C avant la couleur du fond (plus de trame de retard en haut de l'écran).
- Testé dans FS-UAE 3.1.66 (A1200, ROM AROS) : 1 106 trames en 22 s, retour au Shell, clavier du système intact ; et sur la copie de la THEA1200 (Kickstart 3.1, Workbench RTG).
