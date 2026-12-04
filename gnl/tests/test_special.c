/* fd qui ne sont pas des fichiers reguliers : /dev/null, socket, fd duplique, stdin ferme, fins de ligne \r\n */
#include "tester.h"
#include <sys/socket.h>

#define S(str) str, sizeof(str) - 1

/* un fils ecrit les morceaux un par un sur une socket, puis ferme */
static int	socket_chunks(const char **chunks)
{
	int		sv[2];
	pid_t	pid;

	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0)
		exit(2);
	pid = fork();
	if (pid == 0)
	{
		close(sv[0]);
		while (*chunks)
		{
			write(sv[1], *chunks, strlen(*chunks));
			usleep(3000);
			chunks++;
		}
		_exit(0);
	}
	close(sv[1]);
	return (sv[0]);
}

int	main(void)
{
	const char	*c1[] = {"un\nde", "ux\ntr", "ois", NULL};
	int			fd;
	int			dup_fd;
	int			saved;

	info("/dev/null : rien a lire");
	fd = open("/dev/null", O_RDONLY);
	CHECK_FD(fd, S(""));
	close(fd);
	info("socket, ecrite en plusieurs morceaux");
	fd = socket_chunks(c1);
	CHECK_FD(fd, S("un\ndeux\ntrois"));
	close(fd);
	wait(NULL);
	info("fd duplique avec dup() : meme contenu que l'original");
	fd = file_with(S("alpha\nbeta\ngamma\n"));
	dup_fd = dup(fd);
	close(fd);
	CHECK_FD(dup_fd, S("alpha\nbeta\ngamma\n"));
	close(dup_fd);
	info("fins de ligne \\r\\n : le \\r fait partie de la ligne");
	CHECK_FILE(S("a\r\nb\r\n\r\nc"));
	info("un \\r seul n'est pas une fin de ligne");
	CHECK_FILE(S("a\rb\rc\n"));
	info("stdin ferme : NULL, sans planter");
	saved = dup(0);
	close(0);
	CHECK_LINE(get_next_line(0), NULL, 0);
	dup2(saved, 0);
	close(saved);
	info("lecture normale juste apres");
	CHECK_FILE(S("fin\n"));
	return (test_end());
}
