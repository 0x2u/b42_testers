/* ft_lstdelone : del sur le content, free du noeud, mais pas du noeud suivant */
#include "tester_list.h"

static int	g_del_calls;
static void	*g_del_arg;

static void	del_free(void *content)
{
	g_del_calls++;
	g_del_arg = content;
	free(content);
}

int	main(void)
{
	char	*content;
	t_list	*next;
	t_list	*a;

	/* dernier noeud */
	content = strdup("hello");
	a = node(content, NULL);
	g_del_calls = 0;
	ft_lstdelone(a, del_free);
	CHECK_INT(g_del_calls, 1);
	CHECK_PTR(g_del_arg, content);
	/* noeud suivi d'un autre : le suivant doit rester intact et utilisable */
	content = strdup("first");
	next = node(strdup("second"), NULL);
	a = node(content, next);
	g_del_calls = 0;
	ft_lstdelone(a, del_free);
	CHECK_INT(g_del_calls, 1);
	CHECK_PTR(g_del_arg, content);
	CHECK_STR(next->content, "second");
	CHECK_PTR(next->next, NULL);
	free(next->content);
	free(next);
	return (test_end());
}
