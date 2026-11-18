/* fd invalides : NULL, sans planter ni fuir */
#include "tester.h"

#define S(str) str, sizeof(str) - 1

int	main(void)
{
	int		fd;
	char	*l;

	info("fd = -1");
	CHECK_LINE(get_next_line(-1), NULL, 0);
	info("fd = -42");
	CHECK_LINE(get_next_line(-42), NULL, 0);
	info("fd = 1000 (pas ouvert)");
	CHECK_LINE(get_next_line(1000), NULL, 0);
	info("fd = INT_MAX");
	CHECK_LINE(get_next_line(INT_MAX), NULL, 0);
	fd = open("/tmp", O_RDONLY);
	info("fd = un dossier (read echoue)");
	CHECK_LINE(get_next_line(fd), NULL, 0);
	close(fd);
	fd = open("/dev/null", O_WRONLY);
	info("fd ouvert en ecriture seule (read echoue)");
	CHECK_LINE(get_next_line(fd), NULL, 0);
	close(fd);
	fd = file_with(S("abc\n"));
	close(fd);
	info("fd deja ferme");
	CHECK_LINE(get_next_line(fd), NULL, 0);
	/* apres des erreurs, un fichier normal doit marcher */
	info("fichier normal apres les erreurs");
	CHECK_FILE(S("ok\nencore\n"));
	/* fd ferme au milieu de la lecture : NULL, puis un autre fichier marche */
	fd = file_with(S("ligne1\nligne2\nligne3\nligne4\n"));
	l = get_next_line(fd);
	info("1re ligne avant fermeture");
	CHECK_LINE(l, "ligne1\n", 7);
	close(fd);
	info("fd ferme au milieu du fichier");
	l = get_next_line(fd);
	(void)l;
	/* tant que la ligne 2 n'est pas entiere dans ton buffer, read est
	   oblige d'echouer : NULL attendu (avec un gros BUFFER_SIZE, rendre
	   "ligne2\n" deja lue est aussi correct) */
	if (BUFFER_SIZE < 14)
		CHECK_LINE(l, NULL, 0);
	else
		free(l);
	return (test_end());
}
