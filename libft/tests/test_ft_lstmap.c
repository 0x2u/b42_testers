/* ft_lstmap : nouvelle liste (f appliquee a chaque content), l'originale ne bouge pas */
#include "tester_list.h"

static int	g_f_calls;

static void	*upper_copy(void *content)
{
	char	*copy;
	size_t	i;

	g_f_calls++;
	copy = strdup(content);
	i = 0;
	while (copy[i])
	{
		copy[i] = toupper(copy[i]);
		i++;
	}
	return (copy);
}

/* libere une liste dont les contents sont en malloc */
static void	free_all(void *lst)
{
	t_list	*next;
	t_list	*cur;

	cur = lst;
	while (cur != NULL)
	{
		next = cur->next;
		free(cur->content);
		free(cur);
		cur = next;
	}
}

int	main(void)
{
	t_list	*lst;
	t_list	*res;

	lst = node("a", node("bc", node("def", NULL)));
	g_f_calls = 0;
	res = ft_lstmap(lst, upper_copy, free);
	CHECK(res != NULL);
	CHECK_INT(g_f_calls, 3);
	CHECK_STR(res->content, "A");
	CHECK_STR(res->next->content, "BC");
	CHECK_STR(res->next->next->content, "DEF");
	CHECK_PTR(res->next->next->next, NULL);
	/* nouveaux noeuds, originale intacte */
	CHECK(res != lst && res->next != lst->next);
	CHECK_STR(lst->content, "a");
	CHECK_STR(lst->next->content, "bc");
	CHECK_STR(lst->next->next->content, "def");
	CHECK_PTR(lst->next->next->next, NULL);
	free_all(res);
	/* un seul noeud */
	free_nodes(lst);
	lst = node("x", NULL);
	res = ft_lstmap(lst, upper_copy, free);
	CHECK(res != NULL);
	CHECK_STR(res->content, "X");
	CHECK_PTR(res->next, NULL);
	free_all(res);
	/* liste vide */
	g_f_calls = 0;
	CHECK_PTR(ft_lstmap(NULL, upper_copy, free), NULL);
	CHECK_INT(g_f_calls, 0);
	/* malloc qui echoue a chaque etape : NULL, et tout ce qui a ete cree est libere */
	free_nodes(lst);
	lst = node("a", node("bc", node("def", node("ghij", NULL))));
	CHECK_MALLOC_FAIL(ft_lstmap(lst, upper_copy, free), free_all);
	free_nodes(lst);
	return (test_end());
}
