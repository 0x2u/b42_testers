/* ************************************************************************** */
/*  tester_list.h : outils des tests de listes (ft_lst*)                      */
/*  a part de tester.h car il a besoin de t_list, pas encore dans libft.h     */
/*  quand tu codes les premieres fonctions.                                   */
/* ************************************************************************** */

#ifndef TESTER_LIST_H
# define TESTER_LIST_H

# include "tester.h"

/* ------------------------------------------------------------------------- */
/*  Un noeud cree a la main (sans utiliser ft_lstnew)                        */
/* ------------------------------------------------------------------------- */

static t_list	*node(void *content, t_list *next)
{
	t_list	*n;

	n = malloc(sizeof(t_list));
	if (n == NULL)
		exit(2);
	n->content = content;
	n->next = next;
	return (n);
}

/* libere les noeuds d'une liste (pas leur contenu) */
static void	free_nodes(t_list *lst)
{
	t_list	*next;

	while (lst != NULL)
	{
		next = lst->next;
		free(lst);
		lst = next;
	}
}

#endif
