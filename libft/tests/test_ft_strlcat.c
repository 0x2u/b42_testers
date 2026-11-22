/* ft_strlcat : comme strlcat (libbsd) : valeur de retour ET contenu du buffer */
#include "tester.h"

#define BUF 40

int	main(void)
{
	const char	*dsts[] = {"", "abc", "0123456789"};
	const char	*srcs[] = {"", "a", "hello", "hello world, how are you"};
	char		mine[BUF];
	char		real[BUF];
	size_t		d;
	size_t		s;
	size_t		size;

	d = 0;
	while (d < sizeof(dsts) / sizeof(dsts[0]))
	{
		s = 0;
		while (s < sizeof(srcs) / sizeof(srcs[0]))
		{
			size = 0;
			while (size <= 30)
			{
				memset(mine, 0x55, BUF);
				memset(real, 0x55, BUF);
				strcpy(mine, dsts[d]);
				strcpy(real, dsts[d]);
				info("dest = \"%s\", src = \"%s\", size = %zu",
					dsts[d], srcs[s], size);
				CHECK_INT(ft_strlcat(mine, srcs[s], size),
					strlcat(real, srcs[s], size));
				info("dest = \"%s\", src = \"%s\", size = %zu",
					dsts[d], srcs[s], size);
				CHECK_MEM(mine, real, BUF);
				size++;
			}
			s++;
		}
		d++;
	}
	return (test_end());
}
