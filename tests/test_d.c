/* %d : 0, negatifs, INT_MIN, INT_MAX, puissances de 10, valeurs aleatoires */
#include "tester.h"

int	main(void)
{
	int		n;
	long	p;
	int		i;

	CHECK_PRINTF("%d", 0);
	CHECK_PRINTF("%d", 1);
	CHECK_PRINTF("%d", -1);
	CHECK_PRINTF("%d", 42);
	CHECK_PRINTF("%d", -42);
	CHECK_PRINTF("%d", INT_MAX);
	CHECK_PRINTF("%d", INT_MIN);
	CHECK_PRINTF("%d", INT_MIN + 1);
	CHECK_PRINTF("%d %d", INT_MIN, INT_MAX);
	CHECK_PRINTF("[%d]", -0);
	CHECK_PRINTF("%d%d%d", 1, -2, 3);
	/* un char / short est promu en int */
	CHECK_PRINTF("%d", (char)-5);
	CHECK_PRINTF("%d", (short)-32768);
	n = -1000;
	while (n <= 1000)
	{
		info("n = %d", n);
		CHECK_PRINTF("%d", n);
		n++;
	}
	p = 10;
	while (p <= 1000000000)
	{
		n = (int)p - 1;
		while (n <= (int)p + 1)
		{
			info("n = %d", n);
			CHECK_PRINTF("%d", n);
			info("n = %d", -n);
			CHECK_PRINTF("%d", -n);
			n++;
		}
		p *= 10;
	}
	i = 0;
	while (i < 2000)
	{
		n = (int)rnd();
		info("n = %d", n);
		CHECK_PRINTF("%d", n);
		i++;
	}
	return (test_end());
}
