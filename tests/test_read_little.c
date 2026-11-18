/*
** "Try to read as little as possible": apres chaque ligne rendue, on regarde
** ou en est le fd (lseek, cote testeur). Tu ne dois pas avoir lu plus d'un
** BUFFER_SIZE au-dela de la fin de la ligne, donc pas tout le fichier.
*/
#include "tester.h"

int	main(void)
{
	char	*content;
	size_t	n;
	size_t	i;
	size_t	pos;
	size_t	len;
	off_t	off;
	off_t	limit;
	int		fd;
	int		num;

	n = 50000;
	content = make_text(n);
	i = 30;
	while (i < n)
	{
		content[i] = '\n';
		i += 31 + (rnd() % 400);
	}
	fd = file_with(content, n);
	pos = 0;
	num = 1;
	while (pos < n)
	{
		len = next_line_len(content + pos, n - pos);
		info("ligne %d", num);
		if (!CHECK_LINE(get_next_line(fd), content + pos, len))
			break ;
		pos += len;
		off = lseek(fd, 0, SEEK_CUR);
		limit = (off_t)(pos + BUFFER_SIZE - 1);
		if (limit > (off_t)n)
			limit = (off_t)n;
		info("ligne %d : %lld octets lus dans le fichier pour %zu rendus "
			"(max %lld)", num, (long long)off, pos, (long long)limit);
		CHECK(off <= limit);
		if (off > limit)
			break ;
		num++;
	}
	close(fd);
	free(content);
	return (test_end());
}
