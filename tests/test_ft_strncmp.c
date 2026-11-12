/* ft_strncmp : meme signe que strncmp (octets compares comme unsigned char) */
#include "tester.h"

int	main(void)
{
	const char	*a[] = {"", "", "a", "abc", "abc", "abc", "abd", "abc", "abcd",
		"test", "\xff", "a", "\x80", "abc\0d", "same", "hello world"};
	const char	*b[] = {"", "a", "", "abc", "abd", "ab", "abc", "abcd", "abc",
		"tesT", "a", "\xff", "\x7f", "abc\0e", "same", "hello there"};
	size_t		i;
	size_t		n;

	i = 0;
	while (i < sizeof(a) / sizeof(a[0]))
	{
		n = 0;
		while (n <= 12)
		{
			info("s1 = \"%s\", s2 = \"%s\", n = %zu", a[i], b[i], n);
			CHECK_SIGN(ft_strncmp(a[i], b[i], n), strncmp(a[i], b[i], n));
			n++;
		}
		info("s1 = \"%s\", s2 = \"%s\", n = 1000", a[i], b[i]);
		CHECK_SIGN(ft_strncmp(a[i], b[i], 1000), strncmp(a[i], b[i], 1000));
		i++;
	}
	return (test_end());
}
