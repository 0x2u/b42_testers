/* ft_substr : sous-chaine de s qui commence a start, de longueur max len */
#include "tester.h"

int	main(void)
{
	char	s[] = "hello world";

	CHECK_STR_FREE(ft_substr("hello world", 6, 5), "world");
	CHECK_STR_FREE(ft_substr("hello world", 0, 5), "hello");
	CHECK_STR_FREE(ft_substr("hello world", 0, 11), "hello world");
	CHECK_STR_FREE(ft_substr("hello world", 4, 3), "o w");
	CHECK_STR_FREE(ft_substr("hello world", 10, 1), "d");
	/* len plus grand que ce qui reste : on s'arrete a la fin de s */
	CHECK_STR_FREE(ft_substr("hello world", 6, 100), "world");
	CHECK_STR_FREE(ft_substr("hello world", 0, 100), "hello world");
	CHECK_STR_FREE(ft_substr("hello world", 6, SIZE_MAX), "world");
	/* len = 0 : chaine vide (pas NULL) */
	CHECK_STR_FREE(ft_substr("hello world", 3, 0), "");
	/* start au bout ou apres la fin de s : chaine vide (pas NULL) */
	CHECK_STR_FREE(ft_substr("hello world", 11, 5), "");
	CHECK_STR_FREE(ft_substr("hello world", 12, 5), "");
	CHECK_STR_FREE(ft_substr("hello world", 1000, 5), "");
	CHECK_STR_FREE(ft_substr("hello world", UINT_MAX, 5), "");
	CHECK_STR_FREE(ft_substr("hello world", UINT_MAX, SIZE_MAX), "");
	/* s vide */
	CHECK_STR_FREE(ft_substr("", 0, 5), "");
	CHECK_STR_FREE(ft_substr("", 0, 0), "");
	CHECK_STR_FREE(ft_substr("", 3, 5), "");
	/* un seul caractere */
	CHECK_STR_FREE(ft_substr("a", 0, 1), "a");
	CHECK_STR_FREE(ft_substr("a", 0, 5), "a");
	CHECK_STR_FREE(ft_substr("a", 1, 5), "");
	/* s n'est pas modifiee */
	free(ft_substr(s, 2, 4));
	CHECK_STR(s, "hello world");
	CHECK_MALLOC_FAIL(ft_substr("hello world", 6, 5), free);
	CHECK_MALLOC_FAIL(ft_substr("hello world", 50, 5), free);
	return (test_end());
}
