/* fichiers : vides, sans \n final, lignes vides, lignes autour de BUFFER_SIZE */
#include "tester.h"

#define S(str) str, sizeof(str) - 1

/* une ligne de n caracteres, suivie (ou non) d'un \n, repetee `count` fois */
static void	lines_of(size_t n, int count, int final_nl)
{
	char	*buf;
	size_t	total;
	size_t	pos;
	int		i;

	total = (n + 1) * (size_t)count;
	buf = malloc(total + 1);
	pos = 0;
	i = 0;
	while (i < count)
	{
		memset(buf + pos, 'a' + (i % 26), n);
		pos += n;
		if (i < count - 1 || final_nl)
			buf[pos++] = '\n';
		i++;
	}
	info("%d ligne(s) de %zu caracteres, %s \\n final", count, n,
		final_nl ? "avec" : "sans");
	CHECK_FILE(buf, pos);
	free(buf);
}

int	main(void)
{
	size_t	sizes[16];
	size_t	k;
	size_t	nsizes;
	char	*big;
	size_t	pos;
	size_t	len;
	int		i;

	info("fichier vide");
	CHECK_FILE(S(""));
	info("un caractere");
	CHECK_FILE(S("a"));
	info("un caractere + \\n");
	CHECK_FILE(S("a\n"));
	info("juste \\n");
	CHECK_FILE(S("\n"));
	info("que des \\n");
	CHECK_FILE(S("\n\n\n\n\n"));
	info("pas de \\n final");
	CHECK_FILE(S("abc\ndef\nghi"));
	info("\\n final");
	CHECK_FILE(S("abc\ndef\nghi\n"));
	info("lignes vides au milieu");
	CHECK_FILE(S("\n\nabc\n\n\ndef\n\n"));
	info("espaces et tabulations");
	CHECK_FILE(S("  \t \n\t\n   x   \n"));
	info("octets > 127 (UTF-8)");
	CHECK_FILE(S("h\xc3\xa9h\xc3\xa9\n\xe2\x82\xac 42\n\xff\xfe\n"));
	/* longueurs de ligne autour de BUFFER_SIZE */
	nsizes = 0;
	sizes[nsizes++] = 1;
	sizes[nsizes++] = 2;
	sizes[nsizes++] = 41;
	sizes[nsizes++] = 42;
	sizes[nsizes++] = 43;
	sizes[nsizes++] = 1000;
	if (BUFFER_SIZE <= 20000)
	{
		if (BUFFER_SIZE > 1)
			sizes[nsizes++] = BUFFER_SIZE - 2;
		sizes[nsizes++] = BUFFER_SIZE - 1;
		sizes[nsizes++] = BUFFER_SIZE;
		sizes[nsizes++] = BUFFER_SIZE + 1;
		sizes[nsizes++] = 2 * BUFFER_SIZE - 1;
		sizes[nsizes++] = 2 * BUFFER_SIZE;
		sizes[nsizes++] = 2 * BUFFER_SIZE + 1;
	}
	k = 0;
	while (k < nsizes)
	{
		if (sizes[k] > 0)
		{
			lines_of(sizes[k], 1, 0);
			lines_of(sizes[k], 1, 1);
			lines_of(sizes[k], 5, 0);
			lines_of(sizes[k], 5, 1);
		}
		k++;
	}
	/* une tres longue ligne */
	lines_of((BUFFER_SIZE < 8 && BUFFER_SIZE > 0) ? 4000 : 20000, 1, 1);
	lines_of((BUFFER_SIZE < 8 && BUFFER_SIZE > 0) ? 4000 : 20000, 3, 0);
	/* beaucoup de lignes de longueurs aleatoires (dont des vides) */
	big = malloc(100000);
	pos = 0;
	i = 0;
	while (i < 1000)
	{
		len = rnd() % 80;
		if (i % 7 == 0)
			len = 0;
		memset(big + pos, 'A' + (i % 26), len);
		pos += len;
		big[pos++] = '\n';
		i++;
	}
	info("1000 lignes de longueurs aleatoires");
	CHECK_FILE(big, pos);
	free(big);
	return (test_end());
}
