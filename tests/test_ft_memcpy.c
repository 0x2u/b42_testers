/* ft_memcpy : copie n octets (zeros et octets > 127 compris), renvoie dest */
#include "tester.h"

#define BUF 64

int	main(void)
{
	unsigned char	src[BUF];
	unsigned char	mine[BUF];
	unsigned char	real[BUF];
	unsigned char	*big_src;
	unsigned char	*big_dst;
	size_t			off;
	size_t			n;

	n = 0;
	while (n < BUF)
	{
		src[n] = (unsigned char)(n * 7);
		n++;
	}
	src[3] = '\0';
	src[4] = 0xff;
	off = 0;
	while (off <= 8)
	{
		n = 0;
		while (off + n <= BUF - 8)
		{
			memset(mine, 0x55, BUF);
			memset(real, 0x55, BUF);
			info("decalage = %zu, n = %zu", off, n);
			CHECK_PTR(ft_memcpy(mine + off, src, n), mine + off);
			memcpy(real + off, src, n);
			info("decalage = %zu, n = %zu", off, n);
			CHECK_MEM(mine, real, BUF);
			n++;
		}
		off++;
	}
	big_src = malloc(100000);
	big_dst = malloc(100000);
	memset(big_src, 'z', 100000);
	big_src[99999] = 'a';
	ft_memcpy(big_dst, big_src, 100000);
	CHECK_MEM(big_dst, big_src, 100000);
	free(big_src);
	free(big_dst);
	return (test_end());
}
