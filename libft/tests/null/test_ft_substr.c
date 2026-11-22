/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester.h"

int	main(void)
{
	CHECK_PTR(ft_substr(NULL, 0, 3), NULL);
	CHECK_PTR(ft_substr(NULL, 0, 0), NULL);
	return (test_end());
}
