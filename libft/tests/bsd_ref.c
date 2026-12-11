/* strlcpy, strlcat et strnstr de reference (comportement des BSD / de libbsd), compiles par run_tests.sh seulement quand libbsd n'est pas installee. */
#include <stddef.h>
#include <string.h>

size_t	b42_strlcpy(char *dst, const char *src, size_t siz)
{
	size_t	n;
	size_t	c;

	n = strlen(src);
	if (siz != 0)
	{
		c = n;
		if (n >= siz)
			c = siz - 1;
		memcpy(dst, src, c);
		dst[c] = '\0';
	}
	return (n);
}

size_t	b42_strlcat(char *dst, const char *src, size_t siz)
{
	size_t	dlen;
	size_t	slen;
	size_t	c;

	slen = strlen(src);
	dlen = 0;
	while (dlen < siz && dst[dlen] != '\0')
		dlen++;
	if (dlen == siz)
		return (siz + slen);
	c = slen;
	if (slen >= siz - dlen)
		c = siz - dlen - 1;
	memcpy(dst + dlen, src, c);
	dst[dlen + c] = '\0';
	return (dlen + slen);
}

char	*b42_strnstr(const char *big, const char *little, size_t len)
{
	size_t	n;

	n = strlen(little);
	if (n == 0)
		return ((char *)big);
	while (*big != '\0' && len >= n)
	{
		if (*big == *little && strncmp(big, little, n) == 0)
			return ((char *)big);
		big++;
		len--;
	}
	return (NULL);
}
