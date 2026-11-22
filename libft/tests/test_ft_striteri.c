/* ft_striteri : f(index, adresse du caractere) pour chaque caractere, dans l'ordre */
#include "tester.h"

static int	g_calls;
static int	g_order_ok;

static void	add_index(unsigned int i, char *c)
{
	*c += i;
}

static void	to_upper(unsigned int i, char *c)
{
	(void)i;
	*c = toupper(*c);
}

static void	count(unsigned int i, char *c)
{
	(void)c;
	if (i != (unsigned int)g_calls)
		g_order_ok = 0;
	g_calls++;
}

int	main(void)
{
	char	a[] = "abc";
	char	b[] = "hello world";
	char	empty[] = "";
	char	single[] = "a";
	char	*big;

	ft_striteri(a, add_index);
	CHECK_STR(a, "ace");
	ft_striteri(b, to_upper);
	CHECK_STR(b, "HELLO WORLD");
	ft_striteri(single, add_index);
	CHECK_STR(single, "a");
	/* chaine vide : f n'est jamais appelee */
	g_calls = 0;
	g_order_ok = 1;
	ft_striteri(empty, count);
	CHECK_INT(g_calls, 0);
	/* f est appelee une fois par caractere, index 0, 1, 2... dans l'ordre */
	big = malloc(10001);
	memset(big, 'a', 10000);
	big[10000] = '\0';
	ft_striteri(big, count);
	CHECK_INT(g_calls, 10000);
	CHECK(g_order_ok);
	free(big);
	return (test_end());
}
