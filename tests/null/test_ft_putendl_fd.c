/* NULL en parametre : pas dans le sujet, mais evite les mauvaises surprises en correction */
#include "tester.h"

int	main(void)
{
	int	fd;

	fd = tmp_open();
	NO_CRASH(ft_putendl_fd(NULL, fd));
	close(fd);
	return (test_end());
}
