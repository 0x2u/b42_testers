# printf_test

Testeur perso pour ft_printf (sujet v1.1 : conversions `cspdiuxX%`).
Un fichier de test par conversion, chaque appel est compare au vrai `printf`.

## Utilisation

```sh
./run_tests.sh                 # Makefile + toutes les conversions
./run_tests.sh d x p           # seulement %d, %x et %p (ou percent, mix)
./run_tests.sh --ub            # cas hors sujet (voir plus bas)
PRINTF=/chemin/vers/printf ./run_tests.sh   # par defaut : le dossier d'ou tu lances le script
```

Prerequis : `cc` avec ASan.

## Ce que fait le script

1. **Makefile**, dans une copie de ton repo (`build/make/`, le tien n'est pas
   touche) : `make` cree `libftprintf.a` a la racine avec `ft_printf` dedans,
   chaque compilation a `-Wall -Wextra -Werror`, un 2e `make` ne refait
   rien (pas de relink), `clean` garde le `.a` mais supprime les `.o`,
   `fclean` supprime le `.a`, `re` marche. `ft_printf.h` doit contenir le
   prototype.
2. Recompile tous tes `.c` (dossier `libft/` compris, sauf ceux qui ont un
   `main`) avec `-Wall -Wextra -Werror -fsanitize=address` dans `build/`.
3. Pour chaque conversion, compile `tests/test_xxx.c` et le lance (10 s max).
   Un test = un programme : un segfault n'arrete pas les autres.

| Resultat | Signification |
|---|---|
| `[ OK ]` | meme affichage et meme valeur de retour que printf, aucune erreur memoire |
| `[ KO ] des verifications echouent` | affichage et retour obtenus / attendus |
| `[ KO ] erreur memoire...` | debordement, fuite, free invalide : le rapport ASan est affiche |
| `[ KO ] timeout` | boucle infinie |

## Ce qui est verifie

- Chaque `CHECK_PRINTF(fmt, ...)` lance `ft_printf` avec la sortie standard
  redirigee dans un fichier temporaire, et `snprintf` avec les memes
  arguments : les **octets ecrits** et la **valeur de retour** doivent etre
  identiques. Si seul le retour est faux, c'est dit.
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
- Les valeurs aleatoires sont toujours les memes d'un lancement a l'autre.

Le "vrai printf" est celui de la glibc (Linux) : `(null)` et `(nil)`.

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
