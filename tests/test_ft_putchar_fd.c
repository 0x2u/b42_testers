/* ft_putchar_fd : ecrit exactement 1 octet sur fd (ici un fichier temporaire) */
#include "tester.h"

int	main(void)
{
	CHECK_OUTPUT(ft_putchar_fd('a', fd), "a");
	CHECK_OUTPUT(ft_putchar_fd('Z', fd), "Z");
	CHECK_OUTPUT(ft_putchar_fd('\n', fd), "\n");
	CHECK_OUTPUT(ft_putchar_fd(' ', fd), " ");
	CHECK_OUTPUT_N(ft_putchar_fd('\0', fd), "\0", 1);
	CHECK_OUTPUT_N(ft_putchar_fd((char)0xff, fd), "\xff", 1);
	CHECK_OUTPUT_N(ft_putchar_fd((char)0x80, fd), "\x80", 1);
	/* fd invalide : ne doit pas planter */
	ft_putchar_fd('a', -1);
	return (test_end());
}
