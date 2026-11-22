/* ft_lstadd_front : new devient le premier noeud, son next est l'ancien premier */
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
	ft_lstadd_front(&lst, a);
	CHECK_PTR(lst, a);
	CHECK_PTR(a->next, NULL);
	/* liste non vide */
	ft_lstadd_front(&lst, b);
	CHECK_PTR(lst, b);
	CHECK_PTR(b->next, a);
	CHECK_PTR(a->next, NULL);
	ft_lstadd_front(&lst, c);
	CHECK_PTR(lst, c);
	CHECK_PTR(c->next, b);
	CHECK_PTR(b->next, a);
	CHECK_STR(lst->content, "c");
	free_nodes(lst);
	return (test_end());
}
