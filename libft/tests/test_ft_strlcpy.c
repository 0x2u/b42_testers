/* ft_strlcpy : comme strlcpy (libbsd) : valeur de retour ET contenu du buffer */
#include "tester.h"

#define BUF 40

int	main(void)
{
	const char	*srcs[] = {"", "a", "hello", "hello world, how are you"};
	char		mine[BUF];
	char		real[BUF];
	size_t		i;
	size_t		size;

	i = 0;
	while (i < sizeof(srcs) / sizeof(srcs[0]))
	{
		size = 0;
		while (size <= 30)
		{
			memset(mine, 0x55, BUF);
			memset(real, 0x55, BUF);
			info("src = \"%s\", size = %zu", srcs[i], size);
			CHECK_INT(ft_strlcpy(mine, srcs[i], size),
				strlcpy(real, srcs[i], size));
			info("src = \"%s\", size = %zu", srcs[i], size);
			CHECK_MEM(mine, real, BUF);
			size++;
		}
		i++;
	}
	return (test_end());
}
