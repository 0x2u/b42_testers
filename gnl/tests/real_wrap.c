/* macOS : pas de -Wl,--wrap. Les .c sont compiles avec -Dmalloc=__wrap_malloc -Dfree=__wrap_free -Dread=__wrap_read ;
** ce fichier (compile SANS ces defines) donne les vraies fonctions. */
#include <stdlib.h>
#include <unistd.h>

void	*__real_malloc(size_t size)
{
	return (malloc(size));
}

void	__real_free(void *ptr)
{
	free(ptr);
}

ssize_t	__real_read(int fd, void *buf, size_t n)
{
	return (read(fd, buf, n));
}
