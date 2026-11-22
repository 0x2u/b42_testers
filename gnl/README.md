# gnl_test

Testeur perso pour get_next_line (sujet v1.3, partie obligatoire).
Chaque test est compile et lance pour plusieurs `BUFFER_SIZE`.

## Utilisation

```sh
./run_tests.sh                    # tous les tests, tous les BUFFER_SIZE
./run_tests.sh files pipe         # seulement ces tests
./run_tests.sh -b "1 42" stdin    # seulement ces BUFFER_SIZE
./run_tests.sh --ub               # BUFFER_SIZE=0 et -1 (hors sujet)
GNL=/chemin/vers/gnl ./run_tests.sh   # par defaut : le dossier d'ou tu lances le script
```

BUFFER_SIZE testes : `1 2 3 5 10 42 100 1000 9999 10000000`.
Prerequis : `cc` avec ASan.

## Ce que fait le script

1. **Regles du sujet** : `get_next_line.c`, `get_next_line_utils.c` et
   `get_next_line.h` a la racine, prototype dans le `.h`, compile avec
   `-Wall -Wextra -Werror` **sans** `-D BUFFER_SIZE` et **avec**.
   Fonctions externes : seulement `read`, `malloc`, `free` (donc pas de
   `lseek`, `printf`...). Pas de variable globale (une `static` dans une
   fonction est autorisee, une `static` hors fonction non).
2. Pour chaque `BUFFER_SIZE`, recompile tes `.c` avec `-fsanitize=address`
   dans `build/bs_N/`, puis compile et lance chaque `tests/test_xxx.c`
   (20 s max, pile limitee a 8 Mo comme sur les postes de 42).

| Resultat | Signification |
|---|---|
| `[ OK ]` | toutes les lignes sont bonnes, aucune erreur memoire, aucune fuite |
| `[ KO ] des verifications echouent` | ligne obtenue / attendue, et le cas (fichier, numero de ligne) |
| `[ KO ] erreur memoire / fuite` | rapport ASan affiche |
| `[ KO ] debordement de pile` | buffer de `BUFFER_SIZE` octets sur la pile (plante avec 10000000) |
| `[ KO ] timeout` | boucle infinie, ou algo trop lent |

## Les tests

| Test | Ce qui est verifie |
|---|---|
| `files` | fichier vide, `"a"`, `"\n"`, que des `\n`, sans `\n` final, lignes vides, octets > 127, lignes de `BUFFER_SIZE - 1`, `BUFFER_SIZE`, `BUFFER_SIZE + 1`, `2 * BUFFER_SIZE`..., une ligne de 20 000 caracteres, 3000 lignes aleatoires. Apres la derniere ligne, 2 appels doivent renvoyer `NULL`. |
| `stdin` | `get_next_line(0)`, stdin redirige depuis un fichier |
| `pipe` | un fd qui n'est pas un fichier : `read` renvoie des morceaux plus petits que `BUFFER_SIZE` sans que ce soit la fin, 200 Ko (plus que le buffer d'un pipe), et la ligne doit etre rendue **sans attendre la fin du pipe** (sinon `KO get_next_line bloque`) |
| `errors` | fd `-1`, non ouvert, `INT_MAX`, un dossier, ouvert en ecriture seule, deja ferme, ferme au milieu de la lecture : `NULL` sans planter ni fuir, puis un fichier normal marche |
| `read_little` | "read as little as possible" : apres chaque ligne, le testeur regarde ou en est le fd. Tu ne dois pas avoir lu plus d'un `BUFFER_SIZE` au-dela de la ligne (donc pas tout le fichier d'un coup) |
| `read_fail` | `read` echoue (`-1`) au 1er appel, puis au 2e, au 3e... L'appel ou l'erreur arrive doit renvoyer `NULL`, sans fuite, et un **autre fichier** lu juste apres doit etre correct : ce qui restait dans ton stash doit avoir ete libere |
| `malloc_fail` | chaque `malloc` echoue tour a tour : `NULL`, sans planter ni fuir, lignes d'avant correctes |

Comportements indefinis non testes (le sujet le dit) : fichier binaire,
fichier modifie entre deux appels. Plusieurs fd en meme temps : pas dans ce
sujet (pas de bonus).

## Mode `--ub` (hors sujet, pour eviter les mauvaises surprises)

`./run_tests.sh --ub` compile avec `-D BUFFER_SIZE=0` puis `-1` (sans
`-Werror`) et verifie que `get_next_line` renvoie `NULL` sans planter.
Un correcteur peut essayer. Test dans `tests/ub/`.

## Ecrire / modifier un test

```c
#include "tester.h"

int	main(void)
{
	CHECK_FILE("ab\ncd", 5);                    // cree le fichier, lit tout, compare
	CHECK_FD(fd, "ab\ncd", 5);                  // pareil sur un fd ouvert (stdin, pipe)
	CHECK_LINE(get_next_line(fd), "ab\n", 3);  // une ligne, puis free
	CHECK_LINE(get_next_line(-1), NULL, 0);    // doit renvoyer NULL
	read_fail_at(2);                           // le 2e read renverra -1
	malloc_fail_at(3);                         // le 3e malloc renverra NULL
	info("BUFFER_SIZE = %d", BUFFER_SIZE);     // precise le cas du CHECK suivant
	return (test_end());
}
```

Tous les outils sont dans `tests/tester.h`. Pour ajouter un test : cree
`tests/test_nom.c` et ajoute `nom` a la liste `TESTS` en haut de
`run_tests.sh`.
