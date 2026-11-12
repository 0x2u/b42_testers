/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester.h"

/* NULL ou tableau vide : les deux sont acceptes, mais pas de plantage */
int	main(void)
{
	NO_CRASH_FREE(ft_split(NULL, ' '));
	return (test_end());
}
