/* ft_memset : meme contenu que memset, renvoie dest, n'ecrit pas hors de [dest, dest + n[ */
#include "tester.h"

#define BUF 64

int	main(void)
{
	const int		values[] = {0, 1, 'A', 127, 128, 255, 256, 321, -1, -129};
	unsigned char	mine[BUF];
	unsigned char	real[BUF];
	size_t			v;
	size_t			off;
	size_t			n;

	v = 0;
	while (v < sizeof(values) / sizeof(values[0]))
	{
		off = 0;
		while (off <= 8)
		{
			n = 0;
			while (off + n <= BUF - 8)
			{
				memset(mine, 0x55, BUF);
				memset(real, 0x55, BUF);
				info("c = %d, decalage = %zu, n = %zu", values[v], off, n);
				CHECK_PTR(ft_memset(mine + off, values[v], n), mine + off);
				memset(real + off, values[v], n);
				info("c = %d, decalage = %zu, n = %zu", values[v], off, n);
				CHECK_MEM(mine, real, BUF);
				n++;
			}
			off++;
		}
		v++;
	}
	return (test_end());
}
