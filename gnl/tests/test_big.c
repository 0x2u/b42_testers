/* gros volumes : 20000 lignes, une ligne de 100000 caracteres, 2000 lignes vides (moins avec un tres petit ou un enorme BUFFER_SIZE) : un algorithme trop lent = timeout */
#include "tester.h"

int	main(void)
{
	char	*buf;
	size_t	pos;
	size_t	len;
	int		i;
	int		lines;
	int		empties;

	/* avec un enorme BUFFER_SIZE chaque appel alloue (et souvent remplit) BUFFER_SIZE octets : on reduit le nombre d'appels */
	lines = (BUFFER_SIZE > 100000) ? 300 : (BUFFER_SIZE < 8 && BUFFER_SIZE > 0) ? 4000 : 20000;
	empties = (BUFFER_SIZE > 100000) ? 100 : 2000;

	/* 30000 lignes de longueurs variees */
	buf = malloc((size_t)lines * 80 + 1);
	pos = 0;
	i = 0;
	while (i < lines)
	{
		len = 1 + (rnd() % 70);
		memset(buf + pos, 'a' + (i % 26), len);
		pos += len;
		buf[pos++] = '\n';
		i++;
	}
	info("%d lignes", lines);
	CHECK_FILE(buf, pos);
	free(buf);
	/* une seule ligne tres longue (plus courte avec un tout petit BUFFER_SIZE : lire octet par octet est lent) */
	len = (BUFFER_SIZE < 8 && BUFFER_SIZE > 0) ? 20000 : 100000;
	buf = make_text(len);
	buf[len - 1] = '\n';
	info("une ligne de %zu caracteres", len);
	CHECK_FILE(buf, len);
	buf[len - 1] = 'z';
	info("une ligne de %zu caracteres sans \\n final", len);
	CHECK_FILE(buf, len);
	free(buf);
	/* beaucoup de lignes vides */
	buf = malloc((size_t)empties + 1);
	memset(buf, '\n', (size_t)empties);
	info("%d lignes vides", empties);
	CHECK_FILE(buf, (size_t)empties);
	free(buf);
	return (test_end());
}
