/*
** read() echoue (renvoie -1) au 1er appel, puis au 2e, puis au 3e...
** L'appel de get_next_line pendant lequel read a echoue doit renvoyer NULL,
** sans fuite. Les lignes rendues avant doivent etre justes. Ensuite, un
** autre fichier doit se lire normalement : ce qui restait de l'ancien doit
** avoir ete libere au moment de l'erreur (sinon il se colle devant).
*/
#include "tester.h"

#define S(str) str, sizeof(str) - 1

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
	while (k < 200)
	{
		fd = file_with(content, n);
		read_fail_at(k);
		pos = 0;
		num = 1;
		while (1)
		{
			g_read_failed = 0;
			l = get_next_line(fd);
			if (g_read_failed)
			{
				info("read echoue (appel numero %d a read), ligne %d", k, num);
				CHECK_LINE(l, NULL, 0);
				break ;
			}
			if (pos >= n)
			{
				free(l);
				break ;
			}
			len = next_line_len(content + pos, n - pos);
			info("ligne %d, avant l'echec de read", num);
			if (!CHECK_LINE(l, content + pos, len))
				break ;
			pos += len;
			num++;
		}
		triggered = g_read_failed;
		read_fail_at(0);
		if (!triggered)
		{
			drain(fd);
			close(fd);
			if (g_read_calls < k)
				break ;
			k++;
			continue ;
		}
		/* sans vider l'ancien fd : ce qui avait ete lu doit avoir ete libere */
		close(fd);
		info("autre fichier juste apres l'echec de read numero %d "
			"(ton stash doit etre vide apres une erreur)", k);
		CHECK_FILE(S("autre\nfichier\n"));
		k++;
	}
	return (test_end());
}
