/*
** Mode --ub : comportements que le sujet ne precise pas. On verifie seulement
** que ft_printf ne plante pas (pas de segfault, pas de lecture hors chaine).
** Le retour n'est pas compare : printf lui-meme varie selon les systemes.
*/
#include "tester.h"

int	main(void)
{
	int	r;

	info("format NULL");
	NO_CRASH(r = ft_printf(NULL));
	info("'%%' seul a la fin du format");
	NO_CRASH(r = ft_printf("%"));
	info("'%%' seul a la fin du format");
	NO_CRASH(r = ft_printf("abc%"));
	info("conversion inconnue");
	NO_CRASH(r = ft_printf("%k"));
	info("conversion inconnue");
	NO_CRASH(r = ft_printf("a%yb%wc"));
	/* stdout ferme : write echoue, printf renvoie -1 */
	{
		int	saved;

		fflush(stdout);
		saved = dup(1);
		close(1);
		r = ft_printf("abc %d", 42);
		dup2(saved, 1);
		close(saved);
		info("sortie standard fermee : printf renvoie -1 (conseille)");
		CHECK_INT(r, -1);
	}
	(void)r;
	return (test_end());
}
