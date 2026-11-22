/* ft_toupper : meme resultat que toupper pour -1 et 0..255 */
#include "tester.h"

int	main(void)
{
	int	c;

	c = -1;
	while (c <= 255)
	{
		info("c = %d", c);
		CHECK_INT(ft_toupper(c), toupper(c));
		c++;
	}
	return (test_end());
}
