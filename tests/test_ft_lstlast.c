/* ft_lstlast : dernier noeud (NULL pour une liste vide) */
#include "tester_list.h"

int	main(void)
{
	t_list	*c;
	t_list	*b;
	t_list	*a;

	CHECK_PTR(ft_lstlast(NULL), NULL);
	c = node("c", NULL);
	CHECK_PTR(ft_lstlast(c), c);
	b = node("b", c);
	CHECK_PTR(ft_lstlast(b), c);
	a = node("a", b);
	CHECK_PTR(ft_lstlast(a), c);
	CHECK_PTR(ft_lstlast(b), c);
	CHECK_PTR(ft_lstlast(c), c);
	free_nodes(a);
	return (test_end());
}
