/*
** malloc echoue au 1er appel, puis au 2e, puis au 3e...
** L'appel de get_next_line ou malloc a echoue doit renvoyer NULL, sans
** planter et sans fuite (verifie par ASan a la fin). Les lignes rendues
** avant l'echec doivent etre justes.
*/
#include "tester.h"

int	main(void)
{
	const char	content[] = "un\ndeux\ntrois\nquatre\ncinq\nsix\nsept\n";
	size_t		n;
	size_t		pos;
	size_t		len;
	int			k;
	int			fd;
	char		*l;
	int			num;
	int			triggered;

	n = sizeof(content) - 1;
	k = 1;
	while (k < 500)
	{
		fd = file_with(content, n);
		malloc_fail_at(k);
		pos = 0;
		num = 1;
		while (num < 100)
		{
			g_malloc_failed = 0;
			l = get_next_line(fd);
			if (g_malloc_failed)
			{
				info("malloc numero %d echoue, ligne %d", k, num);
				CHECK_LINE(l, NULL, 0);
				break ;
			}
			if (pos >= n)
			{
				free(l);
				break ;
			}
			len = next_line_len(content + pos, n - pos);
			info("ligne %d, avant l'echec de malloc", num);
			if (!CHECK_LINE(l, content + pos, len))
				break ;
			pos += len;
			num++;
		}
		triggered = (g_malloc_calls >= k);
		malloc_fail_at(0);
		drain(fd);
		close(fd);
		if (!triggered)
			break ;
		k++;
	}
	return (test_end());
}
