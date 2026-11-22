/* ft_lstnew : nouveau noeud, content = le parametre, next = NULL */
#include "tester_list.h"

int	main(void)
{
	int		x;
	t_list	*a;
	t_list	*b;

	x = 42;
	a = ft_lstnew("hello");
	CHECK(a != NULL);
	CHECK_STR(a->content, "hello");
	CHECK_PTR(a->next, NULL);
	b = ft_lstnew(&x);
	CHECK(b != NULL);
	CHECK(a != b);
	CHECK_PTR(b->content, &x);
	CHECK_PTR(b->next, NULL);
	free(a);
	free(b);
	/* content NULL est valide */
	a = ft_lstnew(NULL);
	CHECK(a != NULL);
	CHECK_PTR(a->content, NULL);
	CHECK_PTR(a->next, NULL);
	free(a);
	CHECK_MALLOC_FAIL(ft_lstnew("hello"), free);
	return (test_end());
}
