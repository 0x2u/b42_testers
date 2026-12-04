/* macOS : pas de -Wl,--wrap. Les .c sont compiles avec -Dmalloc=__wrap_malloc -Dfree=__wrap_free ; ce fichier (sans ces defines) donne les vrais. */
#include <stdlib.h>

void	*__real_malloc(size_t size)
{
	return (malloc(size));
}

void	__real_free(void *ptr)
{
	free(ptr);
}
