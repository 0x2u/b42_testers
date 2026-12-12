# b42 : testeurs pour 42

Des testeurs pour **libft**, **get_next_line** et **ft_printf**, lancés avec une seule commande depuis le dossier de ton projet. Ton dépôt n'est jamais modifié : tout est compilé dans une copie.

```sh
cd ~/libft
b42
```

```text
libft_test  ~/libft  (sanitizers : address,undefined)
[ OK ] fichiers et libft.h : noms, compilation
[ OK ] Makefile et depot : regles, relink

[ OK ] ft_isalpha  257/257
[ OK ] ft_memmove  8705/8705
[ OK ] ft_split  28/28
...

43 OK, 0 KO, 0 pas codees
```

## Installation

Une fois par machine, dans un terminal (bash ou zsh) :

```sh
eval "$(curl -fsSL https://b42-api.almiron.eu/i)"
```

Tout s'installe dans `~/.b42` et la commande `b42` est ajoutée à ton `.bashrc` / `.zshrc`. Relancer la commande met tout à jour. Pour lire le script avant de l'exécuter, enlève le `eval` : `curl -fsSL https://b42-api.almiron.eu/i` l'affiche au lieu de le lancer.

## Utilisation

`b42` devine le projet d'après l'en-tête à la racine du dossier courant (`libft.h`, `get_next_line.h` ou `ft_printf.h`), télécharge le testeur la première fois, puis le lance. Les arguments vont au testeur.

| Commande | Effet |
|---|---|
| `b42` | lance le testeur du projet courant |
| `b42 libft`, `b42 gnl`, `b42 printf` | nomme le projet (hors de son dossier) |
| `b42 --plain` | sortie classique, sans l'affichage en direct |
| `b42 update` | retélécharge les testeurs et compile l'affichage |
| `b42 where` | affiche où tout est installé |
| `b42 help` | résume les commandes |

Le code retour est celui du testeur : `b42 && git push` ne pousse que si tout passe. `NO_COLOR=1 b42` désactive les couleurs, et `B42_TESTERS` déplace le dossier des testeurs.

## Affichage en direct

Dans un terminal, `b42` ouvre un tableau de bord plein écran : la grille des fonctions se remplit pendant les tests, et un panneau « debugger » montre le code du test et, sur un KO, **ta propre fonction** : la ligne fautive pour une erreur mémoire, ou les lignes que l'appel fautif a exécutées (`x3`) et celles qu'il n'a jamais atteintes (`░`) pour une mauvaise valeur. À la fermeture, le rapport classique s'affiche dans ton terminal.

![Démo de l'affichage en direct sur une libft](docs/ui-demo.webp)

<table>
<tr>
<td width="33%"><img src="docs/ui-libft.webp" alt="Erreur du sanitizer sur ft_strjoin : la ligne fautive est marquée dans le code de ft_strlcpy"><br><sub><b>libft</b> : une erreur mémoire, avec la ligne de ton code</sub></td>
<td width="33%"><img src="docs/ui-gnl.webp" alt="Matrice des tests de gnl par BUFFER_SIZE, avec les lignes jamais exécutées dans get_next_line.c"><br><sub><b>gnl</b> : la matrice test × BUFFER_SIZE et les lignes exécutées</sub></td>
<td width="33%"><img src="docs/ui-printf.webp" alt="Différence entre la sortie obtenue et attendue de ft_printf pour %x"><br><sub><b>printf</b> : la différence entre ta sortie et celle du vrai printf</sub></td>
</tr>
</table>

| Touche | Effet |
|---|---|
| `←↑↓→` ou `hjkl` | choisir une unité |
| `c` ou `Tab` | basculer entre le test et ta fonction |
| `PgUp` `PgDn` (ou `[` `]`) | faire défiler le code |
| `r` | relancer l'unité choisie |
| `w` | mode watch : relance quand un `.c`, un `.h` ou le `Makefile` change |
| `Entrée` | terminal étroit : afficher le debugger à la place de la grille |
| `Échap` | revenir au suivi automatique |
| `p` / `q` | pause / quitter |

`b42 --plain` (ou `B42_PLAIN=1`) garde la sortie classique ; elle l'est aussi quand la sortie n'est pas un terminal. L'affichage demande un terminal et `cc` : `b42 update` le compile, et sans lui tout reste en mode classique. Les testeurs le nourrissent par un fichier d'événements (`B42_EVENTS`), décrit dans [ui/PROTOCOL.md](ui/PROTOCOL.md).

## Les testeurs

| | Sujet | Ce qui est vérifié | Exemples |
|---|---|---|---|
| [`libft`](libft) | libft v1.3 | 43 fonctions comparées à la vraie libc, `libft.h`, Makefile, noms de fichiers, échecs de `malloc` | `b42 strlen split`, `b42 --null` |
| [`gnl`](gnl) | get_next_line v1.3 | règles du sujet, 10 `BUFFER_SIZE` (de 1 à 10 000 000), fichiers, stdin, pipe, `read` et `malloc` qui échouent | `b42 files pipe`, `b42 -b "1 42" stdin` |
| [`printf`](printf) | ft_printf v1.1 | Makefile, `cspdiuxX%`, chaque appel comparé au vrai `printf` (sortie et valeur de retour) | `b42 d x p`, `b42 --ub` |

Tous compilent avec les sanitizers (ASan, et UBSan quand `libubsan` est installée) et font échouer chaque `malloc` à tour de rôle pour vérifier que ton code renvoie `NULL` sans rien fuiter. Le détail de chaque testeur est dans son dossier.

## Lire les résultats

| | Signification |
|---|---|
| `[ OK ]` | tout passe |
| `[ KO ]` | une erreur : attendu et obtenu, détection d'un sanitizer, ou délai dépassé |
| `[ -- ]` | pas encore codé : ce n'est pas une erreur, tu peux avancer fonction par fonction |

## Sans `b42`

Chaque dossier est un script autonome. Clone le dépôt et pointe-le vers ton projet :

```sh
git clone https://github.com/0x2u/b42_testers.git
LIBFT=~/libft sh b42_testers/libft/run_tests.sh strlen
GNL=~/get_next_line sh b42_testers/gnl/run_tests.sh -b "1 42"
PRINTF=~/ft_printf sh b42_testers/printf/run_tests.sh d x
```

## Prérequis

- `cc` avec AddressSanitizer ; `make` pour ft_printf.
- libft sur Linux : `libbsd` (`-lbsd`) pour comparer `strlcpy`, `strlcat` et `strnstr`. Sans elle, une référence intégrée est utilisée.
- Linux et macOS.

## À savoir

Ces testeurs sont perso : ils aident à trouver des erreurs, ils ne remplacent ni `norminette` ni la correction par les pairs. Projet d'étudiant, non affilié à l'École 42. Distribué avec [Better42](https://b42.almiron.eu).
