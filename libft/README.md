# libft_test

Testeur perso pour la libft (sujet v1.3 : partie 1 libc, partie 2 additionnelles,
partie 3 listes). 43 fonctions, un fichier de test par fonction.

## Utilisation

```sh
./run_tests.sh                 # toutes les fonctions
./run_tests.sh strlen split    # seulement ft_strlen et ft_split
./run_tests.sh --null          # parties 2 et 3 avec des NULL en parametre (voir plus bas)
LIBFT=/chemin/vers/libft ./run_tests.sh   # par defaut : le dossier d'ou tu lances le script
```

Prerequis : `cc` avec ASan (et UBSan si libubsan est installee, sinon le testeur s'en passe en le disant), et `libbsd` (`<bsd/string.h>`, `-lbsd`) pour
comparer `strlcpy`, `strlcat` et `strnstr` a la reference.

Une fonction qui n'est pas encore dans ta libft est simplement marquee
`[ -- ] pas encore codee`. Rien a configurer pendant que tu avances.

## Ce que fait le script

1. Recompile tes `ft_*.c` avec `-Wall -Wextra -Werror` et
   `-fsanitize=address,undefined` (dans `build/`, ton repo n'est pas touche).
2. Pour chaque fonction codee, compile `tests/test_ft_xxx.c` et le lance
   (5 s max). Un test = un programme : un segfault n'arrete pas les autres.

| Resultat | Signification |
|---|---|
| `[ OK ]` | toutes les verifications passent, aucune erreur memoire |
| `[ KO ] des verifications echouent` | valeur obtenue / attendue affichee |
| `[ KO ] erreur memoire...` | debordement, fuite, free invalide, acces NULL, UB : le rapport ASan est affiche |
| `[ KO ] timeout` | boucle infinie |

## Ce qui est verifie

- Les fonctions de la libc sont comparees a la vraie (`strlen`, `memmove`,
  `strlcpy`...), sur beaucoup de cas : tailles 0, decalages, octets > 127,
  `\0` au milieu, `c` hors de `unsigned char`, chevauchement pour `memmove`.
- `malloc` est mis en echec un appel apres l'autre (`CHECK_MALLOC_FAIL`) :
  la fonction doit renvoyer `NULL` **et** ne rien fuiter (`ft_split`, `ft_lstmap`...).
- Les tests de `ft_lst*` construisent leurs noeuds a la main : un bug dans
  `ft_lstnew` ne fait pas echouer les autres tests.
- Les `ft_put*_fd` ecrivent dans un fichier temporaire, relu ensuite.
- `strncmp` et `memcmp` : seul le signe du resultat est compare (comme le
  dit le man). `signed-integer-overflow` est desactive dans UBSan (sinon
  l'`INT_MIN` de `ft_atoi` / `ft_itoa` est signale alors que tout le monde le fait).
- Comportements indefinis non testes par defaut : pointeurs `NULL` en
  parametre, chevauchement pour `memcpy`, depassement d'`int` dans `ft_atoi`.

## Mode `--null` (hors sujet, pour eviter les mauvaises surprises)

`./run_tests.sh --null` passe `NULL` aux fonctions des parties 2 et 3
(`ft_substr`, `ft_strjoin`, `ft_split`, `ft_lstadd_back`, `ft_lstclear`,
`ft_lstmap`...), la ou le sujet ne dit rien mais ou un correcteur peut essayer.
Il verifie l'absence de plantage, et un retour `NULL` quand c'est le seul choix
logique (`ft_substr(NULL, ...)`). Les fonctions de la partie 1 ne sont pas
concernees : la vraie libc plante aussi sur `NULL`.
Tests dans `tests/null/`.

## Ecrire / modifier un test

```c
#include "tester.h"

int	main(void)
{
	CHECK_STR_FREE(ft_strjoin("ab", "cd"), "abcd");   // resultat malloc : libere pour toi
	CHECK_INT(ft_strlen("abc"), strlen("abc"));       // entiers (int, size_t, char...)
	CHECK_SIGN(ft_strncmp("a", "b", 1), -1);          // meme signe
	CHECK_PTR(ft_strchr(s, 'c'), strchr(s, 'c'));     // pointeurs
	CHECK_MEM(dst, expected, n);                      // n octets
	CHECK_SPLIT(ft_split("a b", ' '), "a", "b", NULL);
	CHECK_OUTPUT(ft_putstr_fd("hi", fd), "hi");       // `fd` = fichier temporaire
	CHECK_MALLOC_FAIL(ft_strdup("abc"), free);        // chaque malloc echoue tour a tour
	info("c = %d", c);                                // precise le cas du CHECK suivant
	return (test_end());
}
```

Tous les outils sont dans `tests/tester.h` (listes : `tests/tester_list.h`).
Pour ajouter une fonction (un bonus par exemple) : cree
`tests/test_ft_nom.c` et ajoute `nom` a la liste en haut de `run_tests.sh`.
