/* ft_strlen : meme resultat que strlen */
#include "tester.h"

int	main(void)
{
	char	*big;
	char	embedded[8];

	CHECK_INT(ft_strlen(""), strlen(""));
	CHECK_INT(ft_strlen("a"), strlen("a"));
	CHECK_INT(ft_strlen("ab"), strlen("ab"));
	CHECK_INT(ft_strlen("Hello, world!"), strlen("Hello, world!"));
	CHECK_INT(ft_strlen("  espaces  "), strlen("  espaces  "));
	CHECK_INT(ft_strlen("tab\tet\nnewline"), strlen("tab\tet\nnewline"));
	CHECK_INT(ft_strlen("\xc3\xa9\xc3\xa0 utf-8"), strlen("\xc3\xa9\xc3\xa0 utf-8"));
	CHECK_INT(ft_strlen("\x7f\x80\xff"), 3);
	big = malloc(100001);
	memset(big, 'x', 100000);
	big[100000] = '\0';
	CHECK_INT(ft_strlen(big), 100000);
	free(big);
	memcpy(embedded, "abc\0def", 8);
	CHECK_INT(ft_strlen(embedded), 3);
	return (test_end());
}
