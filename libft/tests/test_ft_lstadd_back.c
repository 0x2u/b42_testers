/* ft_lstadd_back : new devient le dernier noeud (ou le premier si la liste est vide) */
#include "tester_list.h"

int	main(void)
{
	t_list	*lst;
	t_list	*a;
	t_list	*b;
	t_list	*c;

	a = node("a", NULL);
	b = node("b", NULL);
	c = node("c", NULL);
	/* liste vide */
	lst = NULL;
	ft_lstadd_back(&lst, a);
	CHECK_PTR(lst, a);
	CHECK_PTR(a->next, NULL);
	/* liste non vide : le premier ne change pas, le nouveau est a la fin */
	ft_lstadd_back(&lst, b);
	CHECK_PTR(lst, a);
	CHECK_PTR(a->next, b);
	CHECK_PTR(b->next, NULL);
	ft_lstadd_back(&lst, c);
	CHECK_PTR(lst, a);
	CHECK_PTR(a->next, b);
	CHECK_PTR(b->next, c);
	CHECK_PTR(c->next, NULL);
	free_nodes(lst);
	return (test_end());
}
