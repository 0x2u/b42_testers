/* ft_strnstr : comme strnstr (libbsd) ; ne lit jamais plus de len octets de big */
#include "tester.h"

int	main(void)
{
	const char	*big[] = {"", "abc", "hello world", "aaabaaab", "abcabcabd",
		"lorem ipsum dolor sit amet"};
	const char	*little[] = {"", "a", "abc", "world", "lo w", "aab", "abd",
		"zzz", "amet", "lorem ipsum dolor sit amet and more", "m"};
	char		*buf;
	size_t		b;
	size_t		l;
	size_t		len;

	b = 0;
	while (b < sizeof(big) / sizeof(big[0]))
	{
		l = 0;
		while (l < sizeof(little) / sizeof(little[0]))
		{
			len = 0;
			while (len <= strlen(big[b]) + 2)
			{
				info("big = \"%s\", little = \"%s\", len = %zu",
					big[b], little[l], len);
				CHECK_PTR(ft_strnstr(big[b], little[l], len),
					strnstr(big[b], little[l], len));
				len++;
			}
			l++;
		}
		b++;
	}
	/* big sans \0 final : lire buf[5] ferait hurler ASan */
	buf = malloc(5);
	memcpy(buf, "hello", 5);
	CHECK_PTR(ft_strnstr(buf, "lo", 5), buf + 3);
	CHECK_PTR(ft_strnstr(buf, "loo", 5), NULL);
	CHECK_PTR(ft_strnstr(buf, "hello", 5), buf);
	CHECK_PTR(ft_strnstr(buf, "lo", 4), NULL);
	free(buf);
	return (test_end());
}
