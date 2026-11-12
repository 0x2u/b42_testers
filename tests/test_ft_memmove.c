/* ft_memmove : comme memmove, y compris quand src et dest se chevauchent */
#include "tester.h"

#define BUF 32

static void	fill(unsigned char *buf)
{
	size_t	i;

	i = 0;
	while (i < BUF)
	{
		buf[i] = (unsigned char)(i + 1);
		i++;
	}
}

int	main(void)
{
	unsigned char	mine[BUF];
	unsigned char	real[BUF];
	unsigned char	*big;
	unsigned char	*big_ref;
	size_t			src;
	size_t			dst;
	size_t			n;

	src = 0;
	while (src <= 15)
	{
		dst = 0;
		while (dst <= 15)
		{
			n = 0;
			while (n <= 16)
			{
				fill(mine);
				fill(real);
				info("src = +%zu, dest = +%zu, n = %zu", src, dst, n);
				CHECK_PTR(ft_memmove(mine + dst, mine + src, n), mine + dst);
				memmove(real + dst, real + src, n);
				info("src = +%zu, dest = +%zu, n = %zu", src, dst, n);
				CHECK_MEM(mine, real, BUF);
				n++;
			}
			dst++;
		}
		src++;
	}
	big = malloc(100000);
	big_ref = malloc(100000);
	memset(big, 'a', 100000);
	big[0] = 'b';
	big[99999] = 'c';
	memcpy(big_ref, big, 100000);
	ft_memmove(big + 1, big, 99999);
	memmove(big_ref + 1, big_ref, 99999);
	CHECK_MEM(big, big_ref, 100000);
	free(big);
	free(big_ref);
	return (test_end());
}
