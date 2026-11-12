/* ft_lstclear : del + free sur tous les noeuds, puis *lst = NULL */
#include "tester_list.h"

#define MAX 1000

static int	g_del_calls;
static void	*g_seen[MAX];

static void	del_free(void *content)
{
	if (g_del_calls < MAX)
		g_seen[g_del_calls] = content;
	g_del_calls++;
	free(content);
}

/* construit une liste de n noeuds ; contents[i] = le content du i-eme */
static t_list	*build(int n, void **contents)
{
	t_list	*lst;

	lst = NULL;
	while (n-- > 0)
	{
		contents[n] = strdup("x");
		lst = node(contents[n], lst);
	}
	return (lst);
}

/* chaque content doit avoir ete passe a del une fois, pas plus */
static int	each_deleted_once(void **contents, int n)
{
	int	i;
	int	j;
	int	count;

	i = 0;
	while (i < n)
	{
		count = 0;
		j = 0;
		while (j < n)
			count += (g_seen[j++] == contents[i]);
		if (count != 1)
			return (0);
		i++;
	}
	return (1);
}

int	main(void)
{
	void	*contents[MAX];
	t_list	*lst;

	/* liste vide : rien ne se passe */
	lst = NULL;
	g_del_calls = 0;
	ft_lstclear(&lst, del_free);
	CHECK_PTR(lst, NULL);
	CHECK_INT(g_del_calls, 0);
	/* 1 noeud, 5 noeuds, 1000 noeuds */
	lst = build(1, contents);
	g_del_calls = 0;
	ft_lstclear(&lst, del_free);
	CHECK_PTR(lst, NULL);
	CHECK_INT(g_del_calls, 1);
	CHECK(each_deleted_once(contents, 1));
	lst = build(5, contents);
	g_del_calls = 0;
	ft_lstclear(&lst, del_free);
	CHECK_PTR(lst, NULL);
	CHECK_INT(g_del_calls, 5);
	CHECK(each_deleted_once(contents, 5));
	lst = build(MAX, contents);
	g_del_calls = 0;
	ft_lstclear(&lst, del_free);
	CHECK_PTR(lst, NULL);
	CHECK_INT(g_del_calls, MAX);
	CHECK(each_deleted_once(contents, MAX));
	return (test_end());
}
