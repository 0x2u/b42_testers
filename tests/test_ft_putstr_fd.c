/* ft_putstr_fd : ecrit la chaine, sans le \0 et sans rien ajouter */
#include "tester.h"

int	main(void)
{
	char	*big;

	CHECK_OUTPUT(ft_putstr_fd("hello", fd), "hello");
	CHECK_OUTPUT(ft_putstr_fd("hello world", fd), "hello world");
	CHECK_OUTPUT(ft_putstr_fd("a", fd), "a");
	CHECK_OUTPUT(ft_putstr_fd("", fd), "");
	CHECK_OUTPUT(ft_putstr_fd("line\nbreak\ttab", fd), "line\nbreak\ttab");
	CHECK_OUTPUT(ft_putstr_fd("\n", fd), "\n");
	CHECK_OUTPUT(ft_putstr_fd("\xc3\xa9\xff", fd), "\xc3\xa9\xff");
	CHECK_OUTPUT(ft_putstr_fd("abc\0def", fd), "abc");
	big = malloc(100001);
	memset(big, 'x', 100000);
	big[100000] = '\0';
	CHECK_OUTPUT(ft_putstr_fd(big, fd), big);
	free(big);
	/* fd invalide : ne doit pas planter */
	ft_putstr_fd("hello", -1);
	return (test_end());
}
