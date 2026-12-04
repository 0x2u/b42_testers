# libft_test

Testeur perso pour la libft (sujet v1.3 : partie 1 libc, partie 2 additionnelles,
partie 3 listes). 43 fonctions, un fichier de test par fonction.

## Utilisation

```sh
./run_tests.sh                 # toutes les fonctions
./run_tests.sh strlen split    # seulement ft_strlen et ft_split
./run_tests.sh -v strlen       # detaille : ce que chaque test verifie, plus d'erreurs et de trace par fonction
./run_tests.sh --null          # parties 2 et 3 avec des NULL en parametre (voir plus bas)
LIBFT=/chemin/vers/libft ./run_tests.sh   # par defaut : le dossier d'ou tu lances le script
```

Prerequis : `cc` avec ASan (et UBSan si libubsan est installee, sinon le testeur s'en passe en le disant). Sur Linux, `libbsd` (`<bsd/string.h>`,
`-lbsd`) pour comparer `strlcpy`, `strlcat` et `strnstr` a la reference ; sur Mac rien a installer (ils sont dans la libc). Sur Mac, ASan ne detecte pas les fuites : le testeur compte lui-meme les blocs
`malloc` jamais `free` (il ne voit pas ceux de `strdup` & co de la libc, qui n'ont de toute facon rien a faire dans ta libft).

Une fonction qui n'est pas encore dans ta libft est simplement marquee
`[ -- ] pas encore codee`. Rien a configurer pendant que tu avances.

## Ce que fait le script

1. **Fichiers** : `libft.h`, `Makefile` et les 43 `ft_xxx.c` doivent s'appeler exactement comme ca, **casse comprise** (`Ft_split.c` marche sur Mac, pas sur
   Linux ni sur les PC de 42). Un fichier qui ressemble a un nom attendu absent (`ft_lstaddback.c`) est signale, comme une fonction definie dans le
   mauvais fichier ou un `main()` oublie dans la libft.
2. **Sujet (v1.3)**, lance seulement sur une verification complete (sans nom de fonction), dans une copie (`build/proj`) : Makefile avec `$(NAME)`, `all`,
   `clean`, `fclean`, `re`, `cc -Wall -Wextra -Werror`, `ar` (pas `libtool`), pas de `-std=c99`, **pas de relink**, `libft.a` a la racine, `clean`/`fclean` qui
   nettoient ce qu'il faut ; pas de variable globale ; pas de `restrict` dans `libft.h` ; pas de fichier inutile versionne dans git ; `README.md` avec la 1re
   ligne en italique (*This activity has been created as part of the 42 curriculum by <login>.*) et les sections Description, Instructions, Resources.
   La norme (norminette) n'est pas verifiee ici : lance `norminette` a part.
3. **libft.h** : doit compiler seul (inclure `stddef.h`...), avoir une garde d'inclusion, declarer chaque fonction, avec le prototype du sujet
   (`unsigned int ft_lstsize(t_list *)`, `char **ft_split(char const *, char)`...).
4. Recompile tes `ft_*.c` avec `-Wall -Wextra -Werror` et
   `-fsanitize=address,undefined` (dans `build/`, ton repo n'est pas touche).
5. Pour chaque fonction, compile `tests/test_ft_xxx.c` et le lance
   (5 s max). Un test = un programme : un segfault n'arrete pas les autres.

| Resultat | Signification |
|---|---|
| `[ OK ]` | toutes les verifications passent, aucune erreur memoire, fichier et prototype conformes |
| `[ -- ] pas encore codee` | pas de `ft_xxx.c`, ou fichier sans fonction (le prototype dans `libft.h` suffit : rien ne casse) |
| `[ -- ] depend de ft_yyy` | ta fonction appelle une autre fonction de la libft pas encore codee : pas testable pour l'instant |
| `[ KO ] ft_xxx.c ne compile pas` | les erreurs du compilateur (flags du sujet) |
| `[ KO ] ... non conforme au sujet` | les tests passent mais le prototype, le nom de fichier ou la declaration dans `libft.h` est faux |
| `[ KO ] des verifications echouent` | la ligne du test, le groupe de cas, la valeur obtenue / attendue |
| `[ KO ] erreur memoire...` | debordement, fuite, free invalide, acces NULL, UB : type d'erreur, ligne de TON code et ligne du test qui l'a declenchee |
| `[ KO ] timeout` | boucle infinie |

Les compilations et les tests tournent en parallele (un processus par coeur) ; l'affichage reste dans l'ordre du sujet. Un test en timeout est relance seul avant d'etre declare KO.

La sortie reste courte : 3 erreurs detaillees par fonction, les 6 premieres fonctions KO en detail, une ligne pour les suivantes (le nom a relancer est
indique). `-v` montre plus (8 erreurs, 40 lignes de trace, les 6+ fonctions) et, pour chaque test, la liste de ce qu'il verifie.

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
