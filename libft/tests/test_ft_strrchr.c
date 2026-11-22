/* ft_strrchr : meme pointeur que strrchr, y compris pour c = '\0' */
#include "tester.h"

int	main(void)
{
	const char	*strs[] = {"", "hello", "hello world", "aaa", "\xff\xfe abc"};
	size_t		i;
	int			c;

	i = 0;
	while (i < sizeof(strs) / sizeof(strs[0]))
	{
		c = -2;
		while (c <= 300)
		{
			info("s = \"%s\", c = %d", strs[i], c);
			CHECK_PTR(ft_strrchr(strs[i], c), strrchr(strs[i], c));
			c++;
		}
		i++;
	}
	return (test_end());
}
