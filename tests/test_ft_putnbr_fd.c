/* ft_putnbr_fd : ecrit l'entier en decimal (negatifs, 0, INT_MIN, INT_MAX) */
#include "tester.h"

int	main(void)
{
	char	want[16];
	int		n;
	long	p;

	CHECK_OUTPUT(ft_putnbr_fd(0, fd), "0");
	CHECK_OUTPUT(ft_putnbr_fd(7, fd), "7");
	CHECK_OUTPUT(ft_putnbr_fd(-7, fd), "-7");
	CHECK_OUTPUT(ft_putnbr_fd(10, fd), "10");
	CHECK_OUTPUT(ft_putnbr_fd(42, fd), "42");
	CHECK_OUTPUT(ft_putnbr_fd(-42, fd), "-42");
	CHECK_OUTPUT(ft_putnbr_fd(INT_MAX, fd), "2147483647");
	CHECK_OUTPUT(ft_putnbr_fd(INT_MIN, fd), "-2147483648");
	CHECK_OUTPUT(ft_putnbr_fd(INT_MIN + 1, fd), "-2147483647");
	n = -1000;
	while (n <= 1000)
	{
		snprintf(want, sizeof(want), "%d", n);
		info("n = %d", n);
		CHECK_OUTPUT(ft_putnbr_fd(n, fd), want);
		n++;
	}
	p = 10;
	while (p <= 1000000000)
	{
		n = (int)p - 1;
		while (n <= (int)p + 1)
		{
			snprintf(want, sizeof(want), "%d", n);
			info("n = %d", n);
			CHECK_OUTPUT(ft_putnbr_fd(n, fd), want);
			snprintf(want, sizeof(want), "%d", -n);
			info("n = %d", -n);
			CHECK_OUTPUT(ft_putnbr_fd(-n, fd), want);
			n++;
		}
		p *= 10;
	}
	/* fd invalide : ne doit pas planter */
	ft_putnbr_fd(42, -1);
	return (test_end());
}
