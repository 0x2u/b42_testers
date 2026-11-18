/* %u : 0, UINT_MAX, et des int negatifs (lus comme unsigned) */
#include "tester.h"

int	main(void)
{
	unsigned int	u;
	unsigned long	p;
	int				i;

	CHECK_PRINTF("%u", 0u);
	CHECK_PRINTF("%u", 1u);
	CHECK_PRINTF("%u", 42u);
	CHECK_PRINTF("%u", UINT_MAX);
	CHECK_PRINTF("%u", UINT_MAX - 1);
	CHECK_PRINTF("%u", (unsigned int)INT_MAX);
	CHECK_PRINTF("%u", (unsigned int)INT_MAX + 1);
	/* un int negatif passe a %u : 4294967295 pour -1 */
	CHECK_PRINTF("%u", -1);
	CHECK_PRINTF("%u", -42);
	CHECK_PRINTF("%u", INT_MIN);
	CHECK_PRINTF("%u %u", 0u, UINT_MAX);
	u = 0;
	while (u <= 1000)
	{
		info("u = %u", u);
		CHECK_PRINTF("%u", u);
		u++;
	}
	p = 10;
	while (p <= 1000000000)
	{
		u = (unsigned int)p - 1;
		while (u <= (unsigned int)p + 1)
		{
			info("u = %u", u);
			CHECK_PRINTF("%u", u);
			u++;
		}
		p *= 10;
	}
	i = 0;
	while (i < 2000)
	{
		u = rnd();
		info("u = %u", u);
		CHECK_PRINTF("%u", u);
		i++;
	}
	return (test_end());
}
