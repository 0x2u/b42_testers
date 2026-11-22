/* ft_itoa : l'entier en chaine (negatifs, 0, INT_MIN, INT_MAX) */
#include "tester.h"

int	main(void)
{
	char	want[16];
	long	p;
	int		n;

	CHECK_STR_FREE(ft_itoa(0), "0");
	CHECK_STR_FREE(ft_itoa(1), "1");
	CHECK_STR_FREE(ft_itoa(-1), "-1");
	CHECK_STR_FREE(ft_itoa(9), "9");
	CHECK_STR_FREE(ft_itoa(10), "10");
	CHECK_STR_FREE(ft_itoa(-10), "-10");
	CHECK_STR_FREE(ft_itoa(42), "42");
	CHECK_STR_FREE(ft_itoa(-42), "-42");
	CHECK_STR_FREE(ft_itoa(123456789), "123456789");
	CHECK_STR_FREE(ft_itoa(-987654321), "-987654321");
	CHECK_STR_FREE(ft_itoa(INT_MAX), "2147483647");
	CHECK_STR_FREE(ft_itoa(INT_MIN), "-2147483648");
	CHECK_STR_FREE(ft_itoa(INT_MIN + 1), "-2147483647");
	/* tous les entiers de -1000 a 1000 */
	n = -1000;
	while (n <= 1000)
	{
		snprintf(want, sizeof(want), "%d", n);
		info("n = %d", n);
		CHECK_STR_FREE(ft_itoa(n), want);
		n++;
	}
	/* autour des puissances de 10 : 9, 10, 11, 99, 100, 101... */
	p = 10;
	while (p <= 1000000000)
	{
		n = (int)p - 1;
		while (n <= (int)p + 1)
		{
			snprintf(want, sizeof(want), "%d", n);
			info("n = %d", n);
			CHECK_STR_FREE(ft_itoa(n), want);
			snprintf(want, sizeof(want), "%d", -n);
			info("n = %d", -n);
			CHECK_STR_FREE(ft_itoa(-n), want);
			n++;
		}
		p *= 10;
	}
	CHECK_MALLOC_FAIL(ft_itoa(42), free);
	CHECK_MALLOC_FAIL(ft_itoa(-2147483648), free);
	return (test_end());
}
