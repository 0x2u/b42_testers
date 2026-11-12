/* ft_memcmp : meme signe que memcmp (unsigned char, ne s'arrete pas au \0) */
#include "tester.h"

int	main(void)
{
	const unsigned char	a[] = "abc\0def\xff";
	const unsigned char	b[] = "abc\0deg\x01";
	const unsigned char	c[] = "abc\0def\xff";
	const unsigned char	d[] = "\xff";
	const unsigned char	e[] = "\x01";
	size_t				n;

	n = 0;
	while (n <= 8)
	{
		info("n = %zu (a/b)", n);
		CHECK_SIGN(ft_memcmp(a, b, n), memcmp(a, b, n));
		info("n = %zu (b/a)", n);
		CHECK_SIGN(ft_memcmp(b, a, n), memcmp(b, a, n));
		info("n = %zu (a/c, identiques)", n);
		CHECK_SIGN(ft_memcmp(a, c, n), memcmp(a, c, n));
		n++;
	}
	CHECK_SIGN(ft_memcmp(d, e, 1), memcmp(d, e, 1));
	CHECK_SIGN(ft_memcmp(e, d, 1), memcmp(e, d, 1));
	CHECK_SIGN(ft_memcmp("", "a", 0), 0);
	return (test_end());
}
