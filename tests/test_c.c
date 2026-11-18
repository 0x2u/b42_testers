/* %c : un caractere, y compris '\0', les octets > 127 et un int hors char */
#include "tester.h"

int	main(void)
{
	int	c;

	CHECK_PRINTF("%c", 'a');
	CHECK_PRINTF("%c", '0');
	CHECK_PRINTF("%c", ' ');
	CHECK_PRINTF("%c", '%');
	CHECK_PRINTF("%c", '\n');
	CHECK_PRINTF("%c", '\0');
	CHECK_PRINTF("%c%c%c", 'a', '\0', 'b');
	CHECK_PRINTF("[%c]", 'x');
	CHECK_PRINTF(" %c %c %c ", '1', '2', '3');
	CHECK_PRINTF("%c%c", 'a', 'b');
	c = -128;
	while (c <= 255)
	{
		info("c = %d", c);
		CHECK_PRINTF("%c", c);
		c++;
	}
	/* un int est passe : seul l'octet de poids faible compte */
	CHECK_PRINTF("%c", 256 + 'A');
	CHECK_PRINTF("%c", -1);
	return (test_end());
}
