/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester_list.h"

int	main(void)
{
	t_list	*lst;

	lst = node("a", node("b", NULL));
	NO_CRASH(ft_lstiter(lst, NULL));
	CHECK_PTR(lst->next->next, NULL);
	free_nodes(lst);
	NO_CRASH(ft_lstiter(NULL, NULL));
	return (test_end());
}
