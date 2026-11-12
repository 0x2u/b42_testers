/* ft_strdup : nouvelle copie independante (malloc strlen + 1) */
#include "tester.h"

int	main(void)
{
	const char	*cases[] = {"", "a", "hello", "with\ttab\nand newline",
		"\xc3\xa9\xff"};
	char		src[] = "original";
	char		*copy;
	size_t		i;

	i = 0;
	while (i < sizeof(cases) / sizeof(cases[0]))
	{
		copy = ft_strdup(cases[i]);
		CHECK(copy != cases[i]);
		CHECK_STR_FREE(copy, cases[i]);
		i++;
	}
	copy = ft_strdup(src);
	copy[0] = 'X';
	CHECK_STR(src, "original");
	CHECK_STR_FREE(copy, "Xriginal");
	CHECK_MALLOC_FAIL(ft_strdup("hello"), free);
	return (test_end());
}
