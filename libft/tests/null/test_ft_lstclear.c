/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester_list.h"

/* del NULL : les noeuds doivent quand meme etre liberes (sinon fuite) */
int	main(void)
{
	t_list	*lst;

	NO_CRASH(ft_lstclear(NULL, free));
	NO_CRASH(ft_lstclear(NULL, NULL));
	lst = node("a", node("b", NULL));
	NO_CRASH(ft_lstclear(&lst, NULL));
	CHECK_PTR(lst, NULL);
	return (test_end());
}
