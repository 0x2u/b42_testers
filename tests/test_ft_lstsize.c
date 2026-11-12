/* ft_lstsize : nombre de noeuds (0 pour une liste vide) */
#include "tester_list.h"

int	main(void)
{
	t_list	*lst;
	int		i;

	CHECK_INT(ft_lstsize(NULL), 0);
	lst = NULL;
	i = 0;
	while (i < 1000)
	{
		lst = node("x", lst);
		i++;
		if (i <= 5 || i == 10 || i == 100 || i == 1000)
		{
			info("%d noeuds", i);
			CHECK_INT(ft_lstsize(lst), i);
		}
	}
	free_nodes(lst);
	return (test_end());
}
