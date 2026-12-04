/* %X : hexa MAJUSCULE d'un unsigned int (un int negatif donne FFFFFFFF...) */
#include "tester.h"

int	main(void)
{
	unsigned int	u;
	int				i;

	CHECK_PRINTF("%X", 0u);
	CHECK_PRINTF("%X", 1u);
	CHECK_PRINTF("%X", 9u);
	CHECK_PRINTF("%X", 10u);
	CHECK_PRINTF("%X", 15u);
	CHECK_PRINTF("%X", 16u);
	CHECK_PRINTF("%X", 255u);
	CHECK_PRINTF("%X", 256u);
	CHECK_PRINTF("%X", 0xdeadbeefu);
	CHECK_PRINTF("%X", UINT_MAX);
	CHECK_PRINTF("%X", (unsigned int)INT_MAX);
	CHECK_PRINTF("%X", -1);
	CHECK_PRINTF("%X", -42);
	CHECK_PRINTF("%X", INT_MIN);
	CHECK_PRINTF("%X %X", 0u, UINT_MAX);
	/* plusieurs int negatifs a la suite (va_arg avec le mauvais type) */
	CHECK_PRINTF("%X %X %X %X %X %X %X %X", -1, -2, -3, -4, -5, -6, -7, -8);
	u = 0;
	while (u <= 600)
	{
		info("u = %u", u);
		CHECK_PRINTF("%X", u);
		u++;
	}
	i = 0;
	while (i < 2000)
	{
		u = rnd();
		info("u = %u", u);
		CHECK_PRINTF("%X", u);
		i++;
	}
	return (test_end());
}
