/* ft_strmapi : nouvelle chaine, f(index, caractere) pour chaque caractere */
#include "tester.h"

static char	add_index(unsigned int i, char c)
{
	return (c + i);
}

static char	index_digit(unsigned int i, char c)
{
	(void)c;
	return ('0' + i % 10);
}

static char	upper_even(unsigned int i, char c)
{
	if (i % 2 == 0)
		return (toupper(c));
	return (c);
}

static char	same(unsigned int i, char c)
{
	(void)i;
	return (c);
}

int	main(void)
{
	char	src[] = "hello";
	char	*big;
	char	*res;

	CHECK_STR_FREE(ft_strmapi("abc", add_index), "ace");
	CHECK_STR_FREE(ft_strmapi("xyz", index_digit), "012");
	CHECK_STR_FREE(ft_strmapi("hello world", upper_even), "HeLlO WoRlD");
	CHECK_STR_FREE(ft_strmapi("a", add_index), "a");
	/* chaine vide : chaine vide (pas NULL) */
	CHECK_STR_FREE(ft_strmapi("", add_index), "");
	/* la chaine d'origine ne bouge pas */
	free(ft_strmapi(src, add_index));
	CHECK_STR(src, "hello");
	/* longue chaine : l'index monte jusqu'au bout */
	big = malloc(10001);
	memset(big, 'a', 10000);
	big[10000] = '\0';
	res = ft_strmapi(big, same);
	CHECK_STR(res, big);
	free(res);
	res = ft_strmapi(big, index_digit);
	CHECK(res != NULL && res[9999] == '9' && res[10000] == '\0'
		&& res[1234] == '4');
	free(res);
	free(big);
	CHECK_MALLOC_FAIL(ft_strmapi("hello", add_index), free);
	return (test_end());
}
