/* %i (comme %d) : 0, negatifs, INT_MIN, INT_MAX, puissances de 10, valeurs aleatoires */
#include "tester.h"

int	main(void)
{
	int		n;
	long	p;
	int		i;

	CHECK_PRINTF("%i", 0);
	CHECK_PRINTF("%i", 1);
	CHECK_PRINTF("%i", -1);
	CHECK_PRINTF("%i", 42);
	CHECK_PRINTF("%i", -42);
	CHECK_PRINTF("%i", INT_MAX);
	CHECK_PRINTF("%i", INT_MIN);
	CHECK_PRINTF("%i", INT_MIN + 1);
	CHECK_PRINTF("%i %i", INT_MIN, INT_MAX);
	CHECK_PRINTF("[%i]", -0);
	CHECK_PRINTF("%i%i%i", 1, -2, 3);
	/* un char / short est promu en int */
	CHECK_PRINTF("%i", (char)-5);
	CHECK_PRINTF("%i", (short)-32768);
	n = -1000;
	while (n <= 1000)
	{
		info("n = %d", n);
		CHECK_PRINTF("%i", n);
		n++;
	}
	p = 10;
	while (p <= 1000000000)
	{
		n = (int)p - 1;
		while (n <= (int)p + 1)
		{
			info("n = %d", n);
			CHECK_PRINTF("%i", n);
			info("n = %d", -n);
			CHECK_PRINTF("%i", -n);
			n++;
		}
		p *= 10;
	}
	i = 0;
	while (i < 2000)
	{
		n = (int)rnd();
		info("n = %d", n);
		CHECK_PRINTF("%i", n);
		i++;
	}
	return (test_end());
}
