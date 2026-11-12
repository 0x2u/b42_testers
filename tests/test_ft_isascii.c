/* ft_isascii : doit renvoyer exactement 1 ou 0, comme isascii != 0, pour -1 et 0..255 */
#include "tester.h"

int	main(void)
{
	int	c;

	c = -1;
	while (c <= 255)
	{
		info("c = %d", c);
		CHECK_INT(ft_isascii(c), isascii(c) != 0);
		c++;
	}
	return (test_end());
}
