/* ft_split : tableau de mots termine par NULL, chaque mot et le tableau en malloc */
#include "tester.h"

int	main(void)
{
	char	*big;
	char	**tab;
	char	*word;
	size_t	i;

	CHECK_SPLIT(ft_split("hello world", ' '), "hello", "world", NULL);
	CHECK_SPLIT(ft_split("a b c d e", ' '), "a", "b", "c", "d", "e", NULL);
	CHECK_SPLIT(ft_split("hello", ' '), "hello", NULL);
	CHECK_SPLIT(ft_split("a", ' '), "a", NULL);
	/* separateurs au debut, a la fin, repetes : pas de mot vide */
	CHECK_SPLIT(ft_split("  hello   world  ", ' '), "hello", "world", NULL);
	CHECK_SPLIT(ft_split(" a ", ' '), "a", NULL);
	CHECK_SPLIT(ft_split("a,b,,c,", ','), "a", "b", "c", NULL);
	CHECK_SPLIT(ft_split(",,,a,,,b,,,", ','), "a", "b", NULL);
	/* rien a renvoyer : un tableau qui ne contient que NULL (pas NULL) */
	CHECK_SPLIT(ft_split("", ' '), NULL);
	CHECK_SPLIT(ft_split(" ", ' '), NULL);
	CHECK_SPLIT(ft_split("     ", ' '), NULL);
	/* le separateur peut etre n'importe quel caractere */
	CHECK_SPLIT(ft_split("hello world", 'o'), "hell", " w", "rld", NULL);
	CHECK_SPLIT(ft_split("xxhelloxxworldxx", 'x'), "hello", "world", NULL);
	CHECK_SPLIT(ft_split("a\tb\nc", '\t'), "a", "b\nc", NULL);
	CHECK_SPLIT(ft_split("hello", 'z'), "hello", NULL);
	CHECK_SPLIT(ft_split("a b", 'a'), " b", NULL);
	CHECK_SPLIT(ft_split("\xff" "a\xff" "b", '\xff'), "a", "b", NULL);
	/* 1000 mots */
	big = malloc(2001);
	i = 0;
	while (i < 1000)
	{
		big[2 * i] = 'w';
		big[2 * i + 1] = ' ';
		i++;
	}
	big[2000] = '\0';
	tab = ft_split(big, ' ');
	i = 0;
	while (tab != NULL && tab[i] != NULL && strcmp(tab[i], "w") == 0)
		i++;
	CHECK_INT(i, 1000);
	CHECK(tab != NULL && tab[i] == NULL);
	free_split(tab);
	free(big);
	/* un mot de 10000 caracteres */
	word = malloc(10001);
	memset(word, 'x', 10000);
	word[10000] = '\0';
	big = malloc(10003);
	big[0] = ' ';
	memcpy(big + 1, word, 10000);
	big[10001] = ' ';
	big[10002] = '\0';
	CHECK_SPLIT(ft_split(big, ' '), word, NULL);
	free(word);
	free(big);
	/* malloc qui echoue a chaque etape : NULL et rien ne fuit */
	CHECK_MALLOC_FAIL(ft_split("hello world foo bar", ' '), free_split);
	CHECK_MALLOC_FAIL(ft_split("hello", ' '), free_split);
	CHECK_MALLOC_FAIL(ft_split("", ' '), free_split);
	return (test_end());
}
