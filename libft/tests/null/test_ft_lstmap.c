/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester_list.h"

static void	*copy(void *content)
{
	return (content);
}

int	main(void)
{
	t_list	*lst;
	t_list	*res;

	lst = node("a", node("b", NULL));
	/* f NULL : rien a appliquer, on attend NULL */
	CHECK_PTR(ft_lstmap(lst, NULL, free), NULL);
	CHECK_PTR(ft_lstmap(NULL, NULL, NULL), NULL);
	/* del NULL : ne sert qu'en cas d'echec, le cas normal doit marcher */
	res = ft_lstmap(lst, copy, NULL);
	CHECK(res != NULL);
	CHECK_STR(res->content, "a");
	CHECK_STR(res->next->content, "b");
	free_nodes(res);
	free_nodes(lst);
	return (test_end());
}
