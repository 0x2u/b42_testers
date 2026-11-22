/* texte seul, chaine vide, plusieurs conversions, retour, pas de buffer */
#include "tester.h"

int	main(void)
{
	int		x;
	char	*null;

	null = NULL;
	CHECK_PRINTF("");
	CHECK_PRINTF("a");
	CHECK_PRINTF("hello world");
	CHECK_PRINTF("\n");
	CHECK_PRINTF("ligne 1\nligne 2\n");
	CHECK_PRINTF("\t tab \t");
	CHECK_PRINTF("%c%s%p%d%i%u%x%X%%", 'a', "bc", (void *)&x, -1, 2, 3u,
		255u, 255u);
	CHECK_PRINTF("c=%c s=%s p=%p d=%d i=%i u=%u x=%x X=%X %%", 'Z', "str",
		NULL, INT_MIN, INT_MAX, UINT_MAX, 0xabcu, 0xabcu);
	CHECK_PRINTF("%s%s%s%s%s", "a", "", "b", null, "c");
	CHECK_PRINTF("%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
		1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20);
	CHECK_PRINTF("%c %d %c %d %c %d", 'a', 1, 'b', -2, 'c', 3);
	CHECK_PRINTF("%s = %d (0x%x)", "valeur", 255, 255u);
	CHECK_PRINTF("[%p][%s][%c]", NULL, null, '\0');
	CHECK_PRINTF("%d%s%d", 1, "", 2);
	/* la valeur de retour d'un appel avec beaucoup de texte */
	CHECK_PRINTF("Lorem ipsum dolor sit amet, consectetur adipiscing elit, "
		"sed do eiusmod tempor incididunt ut labore et dolore magna aliqua %d",
		42);
	/* pas de buffer : ce qui est ecrit l'est tout de suite, dans l'ordre */
	CHECK_OUTPUT((ft_printf("a"), write(1, "b", 1), ft_printf("c%d", 1),
			write(1, "|", 1), ft_printf("%s\n", "fin")), "ab" "c1|fin\n");
	/* appels successifs : rien ne doit rester d'un appel a l'autre */
	CHECK_OUTPUT((ft_printf("%d", 1), ft_printf("%d", 2), ft_printf("%s", "3")),
		"123");
	return (test_end());
}
