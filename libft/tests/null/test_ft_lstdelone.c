/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester_list.h"

/* del NULL : le noeud doit quand meme etre libere (sinon fuite) */
int	main(void)
{
	NO_CRASH(ft_lstdelone(NULL, free));
	NO_CRASH(ft_lstdelone(NULL, NULL));
	NO_CRASH(ft_lstdelone(node("a", NULL), NULL));
	return (test_end());
}
