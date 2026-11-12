/* ft_putendl_fd : ecrit la chaine puis un '\n' */
#include "tester.h"

int	main(void)
{
	char	*big;
	char	*want;

	CHECK_OUTPUT(ft_putendl_fd("hello", fd), "hello\n");
	CHECK_OUTPUT(ft_putendl_fd("hello world", fd), "hello world\n");
	CHECK_OUTPUT(ft_putendl_fd("a", fd), "a\n");
	CHECK_OUTPUT(ft_putendl_fd("", fd), "\n");
	CHECK_OUTPUT(ft_putendl_fd("already\n", fd), "already\n\n");
	CHECK_OUTPUT(ft_putendl_fd("abc\0def", fd), "abc\n");
	big = malloc(100001);
	want = malloc(100002);
	memset(big, 'x', 100000);
	big[100000] = '\0';
	memcpy(want, big, 100000);
	want[100000] = '\n';
	CHECK_OUTPUT_N(ft_putendl_fd(big, fd), want, 100001);
	free(big);
	free(want);
	/* fd invalide : ne doit pas planter */
	ft_putendl_fd("hello", -1);
	return (test_end());
}
