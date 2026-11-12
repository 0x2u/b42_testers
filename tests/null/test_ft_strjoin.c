/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester.h"

int	main(void)
{
	CHECK_PTR(ft_strjoin(NULL, NULL), NULL);
	NO_CRASH_FREE(ft_strjoin(NULL, "a"));
	NO_CRASH_FREE(ft_strjoin("a", NULL));
	return (test_end());
}
