/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester.h"

int	main(void)
{
	CHECK_PTR(ft_strtrim(NULL, " "), NULL);
	NO_CRASH_FREE(ft_strtrim("abc", NULL));
	NO_CRASH_FREE(ft_strtrim(NULL, NULL));
	return (test_end());
}
