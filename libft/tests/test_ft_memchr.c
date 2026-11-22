/* ft_memchr : meme pointeur que memchr (ne s'arrete pas au \0, c converti en unsigned char) */
#include "tester.h"

int	main(void)
{
	const unsigned char	data[] = {'a', 'b', 0, 'c', 'd', 0xff, 'e', 'f'};
	int					c;
	size_t				n;

	c = -2;
	while (c <= 300)
	{
		n = 0;
		while (n <= sizeof(data))
		{
			info("c = %d, n = %zu", c, n);
			CHECK_PTR(ft_memchr(data, c, n), memchr(data, c, n));
			n++;
		}
		c++;
	}
	return (test_end());
}
