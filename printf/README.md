# printf_test

Testeur perso pour ft_printf (sujet v1.1 : conversions `cspdiuxX%`).
Un fichier de test par conversion, chaque appel est compare au vrai `printf`.

## Utilisation

```sh
./run_tests.sh                 # sujet + Makefile + toutes les conversions
./run_tests.sh d x p           # seulement %d, %x et %p (ou percent, mix, malloc, big)
./run_tests.sh -v d            # detaille : ce que chaque test verifie, plus d'erreurs et de trace
./run_tests.sh --ub            # cas hors sujet (voir plus bas)
PRINTF=/chemin/vers/printf ./run_tests.sh   # par defaut : le dossier d'ou tu lances le script
```

Prerequis : `cc` avec ASan. Marche sur Linux et sur Mac (rien a installer). Sur Mac, ASan ne detecte pas les fuites : le testeur compte lui-meme
les blocs `malloc` jamais `free` et inatteignables.

## Ce que fait le script

1. **Sujet (v1.1)** : `ft_printf.h` et `Makefile` a la racine, noms exacts **casse comprise** (`Makefile` / `makefile` marche sur Mac, pas sur Linux) ;
   `ft_printf.h` compile seul, a une garde d'inclusion et le prototype exact `int ft_printf(const char *, ...);` ; fonctions externes
   limitees a `write`, `malloc`, `free` (et ta libft) ; README (1re ligne en italique, Description, Instructions, Resources, explication de
   l'algorithme et de la structure de donnees) ; pas de fichier hors sujet dans git.
2. **Makefile**, dans une copie de ton repo (`build/make/`, le tien n'est pas touche) : `$(NAME)`, `all`, `clean`, `fclean`, `re` ; `make` cree
   `libftprintf.a` a la racine avec `ft_printf` dedans ; chaque compilation passe par `cc` avec `-Wall -Wextra -Werror` ; la lib est
   faite avec `ar` (pas `libtool`) ; **pas de relink** ; `clean` garde le `.a` mais supprime les `.o` ; `fclean` supprime le `.a` ; `re` reconstruit.
3. Recompile tous tes `.c` (dossier `libft/` compris, sauf ceux qui ont un `main`) avec `-Wall -Wextra -Werror` et
   `-fsanitize=address,undefined` dans `build/`.
4. Chaque `tests/test_xxx.c` est compile et lance (10 s max), en parallele (un processus par coeur) ; l'affichage reste dans l'ordre du sujet.
   Un test = un programme : un segfault n'arrete pas les autres.

| Resultat | Signification |
|---|---|
| `[ OK ]` | meme affichage et meme valeur de retour que printf, aucune erreur memoire, aucune fuite |
| `[ KO ] des verifications echouent` | la ligne du test, affichage et retour obtenus / attendus |
| `[ KO ] erreur memoire...` | debordement, fuite, free invalide : type d'erreur, lignes de TON code, ligne du test qui l'a declenche |
| `[ KO ] symbole(s) non defini(s)` | une fonction appelee n'est dans aucun `.c` |
| `[ KO ] timeout` | boucle infinie |
| `[ -- ] note` | un `va_list` passe **par valeur** : ca marche sur x86_64 (PC de 42) mais pas sur ARM (Mac M1/M2) : chaque conversion relit le meme argument. Passe un `va_list *` |

La sortie reste courte : 3 erreurs detaillees par test, les 5 premiers tests KO en detail, une ligne pour les suivants. `-v` montre plus.

## Ce qui est verifie

- Chaque `CHECK_PRINTF(fmt, ...)` lance `ft_printf` avec la sortie standard
  redirigee dans un fichier temporaire, et une reference (le printf de la glibc, reimplemente dans `tests/tester.h` pour les conversions du
  sujet) avec les memes arguments : les **octets ecrits** et la **valeur de retour** doivent etre identiques. Si seul le retour est faux, c'est dit.
- `%c` : tous les octets de -128 a 255, `'\0'` (qui doit etre ecrit et
  compte), un `int` > 255.
- `%s` : chaine vide, 20 000 caracteres, octets > 127, `NULL` → `(null)`.
- `%p` : pile, tas, fonction, `NULL` → `(nil)`, `ULONG_MAX`, 2000 adresses
  aleatoires.
- `%d` / `%i` : `INT_MIN`, `INT_MAX`, -1000..1000, puissances de 10 ± 1,
  2000 valeurs aleatoires.
- `%u` / `%x` / `%X` : `UINT_MAX`, et des **int negatifs** (`-1` → `ffffffff`).
  Le test `"%x %x %x ..."` avec 8 negatifs detecte un `va_arg` lu avec le
  mauvais type (`unsigned long` au lieu de `unsigned int`).
- `%%`, texte sans conversion, format vide, 20 conversions dans un appel.
- **Pas de buffer** (exige par le sujet) : `ft_printf("a")`, puis
  `write(1, "b", 1)`, puis `ft_printf("c")` doit donner `abc`.
- `malloc` : si ton `ft_printf` utilise `malloc`, il est mis en echec un appel apres l'autre : pas de plantage, pas de fuite, et soit `-1`
  soit un affichage complet et juste.
- `big` : `%s` de 500 000 caracteres, format de 5000 caracteres, 3000 appels de suite.
- Les valeurs aleatoires sont toujours les memes d'un lancement a l'autre.

La reference est le printf de la **glibc** (celui des PC de 42), meme sur Mac ou `printf("%p", NULL)` donne `0x0` au lieu de `(nil)` : `(null)` pour
`%s` et `(nil)` pour `%p` sont donc attendus partout. Les fichiers des tests `%x` et `%X` s'appellent `test_hexlow.c` / `test_hexup.c` (`test_x.c`
et `test_X.c` se confondent sur un systeme de fichiers insensible a la casse).

## Mode `--ub` (hors sujet, pour eviter les mauvaises surprises)

`./run_tests.sh --ub` verifie seulement que `ft_printf` ne plante pas avec
`ft_printf(NULL)`, un `%` seul en fin de format, une conversion inconnue
(`%k`). Il verifie aussi que `ft_printf` renvoie `-1` quand `write` echoue
(sortie standard fermee), comme `printf`. Test dans `tests/ub/`.

## Ecrire / modifier un test

```c
#include "tester.h"

int	main(void)
{
	CHECK_PRINTF("%d %s", 42, "abc");          // compare a printf (sortie + retour)
	CHECK_OUTPUT(ft_printf("x"), "x");         // sortie attendue ecrite a la main
	CHECK_INT(ft_printf(""), 0);               // entiers
	info("n = %d", n);                         // precise le cas du CHECK suivant
	return (test_end());
}
```

Tous les outils sont dans `tests/tester.h`. Pour ajouter un test : cree
`tests/test_nom.c` et ajoute `nom` a la liste en haut de `run_tests.sh`.
