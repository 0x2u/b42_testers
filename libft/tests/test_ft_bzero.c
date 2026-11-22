/* ft_bzero : met n octets a 0, comme bzero, sans rien toucher d'autre */
#include "tester.h"

#define BUF 64

int	main(void)
{
	unsigned char	mine[BUF];
	unsigned char	real[BUF];
	size_t			off;
	size_t			n;

	off = 0;
	while (off <= 8)
	{
		n = 0;
		while (off + n <= BUF - 8)
		{
			memset(mine, 0x55, BUF);
			memset(real, 0x55, BUF);
			ft_bzero(mine + off, n);
			bzero(real + off, n);
			info("decalage = %zu, n = %zu", off, n);
			CHECK_MEM(mine, real, BUF);
			n++;
		}
		off++;
	}
	return (test_end());
}
