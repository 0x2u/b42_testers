/* gros volumes : chaine de 500000 caracteres, format de 5000 caracteres, 3000 appels de suite (pas de buffer, pas de fuite) */
#include "tester.h"

int	main(void)
{
	static char	big[500001];
	static char	fmt[5100];
	size_t		i;
	int			n;

	memset(big, 'x', sizeof(big) - 1);
	info("%%s de 500000 caracteres");
	CHECK_PRINTF("%s", big);
	CHECK_PRINTF("<%s>", big);
	i = 0;
	while (i < 5000)
	{
		fmt[i] = (char)('a' + (i % 26));
		i++;
	}
	memcpy(fmt + 2500, "%d%s", 4);
	fmt[5000] = '\0';
	info("format de 5000 caracteres avec 2 conversions au milieu");
	CHECK_PRINTF(fmt, 42, "milieu");
	n = 0;
	while (n < 3000)
	{
		info("appel numero %d", n);
		CHECK_PRINTF("%d %s %x %c|", n, "abc", (unsigned)n * 7919u, 'a' + (n % 26));
		n++;
	}
	return (test_end());
}
