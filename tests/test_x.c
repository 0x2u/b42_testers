/* %x : hexa minuscule d'un unsigned int (un int negatif donne ffffffff...) */
#include "tester.h"

int	main(void)
{
	unsigned int	u;
	int				i;

	CHECK_PRINTF("%x", 0u);
	CHECK_PRINTF("%x", 1u);
	CHECK_PRINTF("%x", 9u);
	CHECK_PRINTF("%x", 10u);
	CHECK_PRINTF("%x", 15u);
	CHECK_PRINTF("%x", 16u);
	CHECK_PRINTF("%x", 255u);
	CHECK_PRINTF("%x", 256u);
	CHECK_PRINTF("%x", 0xdeadbeefu);
	CHECK_PRINTF("%x", UINT_MAX);
	CHECK_PRINTF("%x", (unsigned int)INT_MAX);
	CHECK_PRINTF("%x", -1);
	CHECK_PRINTF("%x", -42);
	CHECK_PRINTF("%x", INT_MIN);
	CHECK_PRINTF("%x %x", 0u, UINT_MAX);
	/* plusieurs int negatifs a la suite (va_arg avec le mauvais type) */
	CHECK_PRINTF("%x %x %x %x %x %x %x %x", -1, -2, -3, -4, -5, -6, -7, -8);
	u = 0;
	while (u <= 600)
	{
		info("u = %u", u);
		CHECK_PRINTF("%x", u);
		u++;
	}
	i = 0;
	while (i < 2000)
	{
		u = rnd();
		info("u = %u", u);
		CHECK_PRINTF("%x", u);
		i++;
	}
	return (test_end());
}
