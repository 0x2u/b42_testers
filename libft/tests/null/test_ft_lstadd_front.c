/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester_list.h"

int	main(void)
{
	t_list	*lst;
	t_list	*a;

	a = node("a", NULL);
	NO_CRASH(ft_lstadd_front(NULL, a));
	/* new NULL : la liste ne change pas */
	lst = a;
	NO_CRASH(ft_lstadd_front(&lst, NULL));
	CHECK_PTR(lst, a);
	CHECK_PTR(a->next, NULL);
	lst = NULL;
	NO_CRASH(ft_lstadd_front(&lst, NULL));
	CHECK_PTR(lst, NULL);
	free_nodes(a);
	return (test_end());
}
