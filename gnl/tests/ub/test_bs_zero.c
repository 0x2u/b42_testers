/* BUFFER_SIZE <= 0 : rien ne peut etre lu, get_next_line doit renvoyer NULL */
#include "tester.h"

int	main(void)
{
	int	fd;

	fd = file_with("abc\ndef\n", 8);
	info("BUFFER_SIZE = %d", (int)BUFFER_SIZE);
	CHECK_LINE(get_next_line(fd), NULL, 0);
	info("BUFFER_SIZE = %d, 2e appel", (int)BUFFER_SIZE);
	CHECK_LINE(get_next_line(fd), NULL, 0);
	close(fd);
	return (test_end());
}
