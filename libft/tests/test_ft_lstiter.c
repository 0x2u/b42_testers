/* ft_lstiter : f sur le content de chaque noeud, dans l'ordre */
#include "tester_list.h"

static int	g_calls;
static void	*g_seen[8];

static void	increment(void *content)
{
	(*(int *)content)++;
}

static void	record(void *content)
{
	if (g_calls < 8)
		g_seen[g_calls] = content;
	g_calls++;
}

int	main(void)
{
	int		v[3];
	t_list	*lst;

	v[0] = 10;
	v[1] = 20;
	v[2] = 30;
	lst = node(&v[0], node(&v[1], node(&v[2], NULL)));
	ft_lstiter(lst, increment);
	CHECK_INT(v[0], 11);
	CHECK_INT(v[1], 21);
	CHECK_INT(v[2], 31);
	/* ordre : du premier au dernier, une fois chacun */
	g_calls = 0;
	ft_lstiter(lst, record);
	CHECK_INT(g_calls, 3);
	CHECK_PTR(g_seen[0], &v[0]);
	CHECK_PTR(g_seen[1], &v[1]);
	CHECK_PTR(g_seen[2], &v[2]);
	/* la liste elle-meme n'est pas modifiee */
	CHECK_PTR(lst->content, &v[0]);
	CHECK_PTR(lst->next->next->next, NULL);
	free_nodes(lst);
	/* liste vide */
	g_calls = 0;
	ft_lstiter(NULL, record);
	CHECK_INT(g_calls, 0);
	return (test_end());
}
