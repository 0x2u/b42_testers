/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester.h"

static void	nothing(unsigned int i, char *c)
{
	(void)i;
	(void)c;
}

int	main(void)
{
	char	s[] = "abc";

	NO_CRASH(ft_striteri(NULL, nothing));
	NO_CRASH(ft_striteri(s, NULL));
	CHECK_STR(s, "abc");
	return (test_end());
}
