/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester.h"

static char	same(unsigned int i, char c)
{
	(void)i;
	return (c);
}

int	main(void)
{
	CHECK_PTR(ft_strmapi(NULL, same), NULL);
	NO_CRASH_FREE(ft_strmapi("abc", NULL));
	return (test_end());
}
