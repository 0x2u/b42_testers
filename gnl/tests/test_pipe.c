/*
** pipe : un fd qui n'est pas un fichier. read() peut renvoyer MOINS que
** BUFFER_SIZE sans que ce soit la fin : seul un retour 0 veut dire EOF.
** Et get_next_line doit rendre la ligne des qu'elle a un \n, sans attendre
** la suite (sinon il bloque, comme sur un terminal).
*/
#include "tester.h"

#define S(str) str, sizeof(str) - 1

static void	on_alarm(int sig)
{
	const char	msg[] = "  \033[31mKO\033[0m get_next_line bloque : il "
		"attend la suite alors qu'une ligne complete est deja arrivee\n"
		"       (read peut renvoyer moins que BUFFER_SIZE : il faut rendre "
		"la ligne des qu'un \\n est lu)\n";

	(void)sig;
	write(2, msg, sizeof(msg) - 1);
	_exit(1);
}

/* un fils ecrit les morceaux un par un, avec une pause entre chaque */
static int	pipe_chunks(const char **chunks)
{
	int		p[2];
	pid_t	pid;

	if (pipe(p) != 0)
		exit(2);
	pid = fork();
	if (pid == 0)
	{
		close(p[0]);
		while (*chunks)
		{
			write(p[1], *chunks, strlen(*chunks));
			usleep(3000);
			chunks++;
		}
		_exit(0);
	}
	close(p[1]);
	return (p[0]);
}

int	main(void)
{
	const char	*c1[] = {"hel", "lo\nwor", "ld\n", "e", "n", "d", NULL};
	const char	*c2[] = {"a\nb\nc\n", "\n", "\n", "last", NULL};
	int			fd;
	int			p[2];
	int			go[2];
	pid_t		pid;
	char		*big;
	size_t		i;

	fd = pipe_chunks(c1);
	info("pipe, ecrit en plusieurs morceaux");
	CHECK_FD(fd, S("hello\nworld\nend"));
	close(fd);
	wait(NULL);
	fd = pipe_chunks(c2);
	info("pipe, lignes vides et pas de \\n final");
	CHECK_FD(fd, S("a\nb\nc\n\n\nlast"));
	close(fd);
	wait(NULL);
	/* plus gros que le buffer d'un pipe (64 Ko) */
	big = make_text(200000);
	i = 99;
	while (i < 200000)
	{
		big[i] = '\n';
		i += 100;
	}
	pipe(p);
	pid = fork();
	if (pid == 0)
	{
		close(p[0]);
		write(p[1], big, 200000);
		_exit(0);
	}
	close(p[1]);
	info("pipe, 200 Ko");
	CHECK_FD(p[0], big, 200000);
	close(p[0]);
	waitpid(pid, NULL, 0);
	free(big);
	/* la ligne doit etre rendue sans attendre la fin du pipe */
	pipe(p);
	pipe(go);
	pid = fork();
	if (pid == 0)
	{
		char	c;

		close(p[0]);
		close(go[1]);
		write(p[1], "premiere\n", 9);
		read(go[0], &c, 1);
		write(p[1], "deuxieme\n", 9);
		_exit(0);
	}
	close(p[1]);
	close(go[0]);
	signal(SIGALRM, on_alarm);
	alarm(2);
	info("pipe encore ouvert, une seule ligne disponible");
	CHECK_LINE(get_next_line(p[0]), "premiere\n", 9);
	alarm(0);
	write(go[1], "x", 1);
	close(go[1]);
	info("pipe, ligne envoyee apres coup");
	CHECK_LINE(get_next_line(p[0]), "deuxieme\n", 9);
	info("pipe ferme : NULL");
	CHECK_LINE(get_next_line(p[0]), NULL, 0);
	close(p[0]);
	waitpid(pid, NULL, 0);
	return (test_end());
}
