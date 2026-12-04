/* macOS : pas de -Wl,--wrap. Les .c sont compiles avec -Dmalloc=__wrap_malloc -Dfree=__wrap_free ; ce fichier (compile SANS ces defines)
** donne les vrais malloc et free. */
#include <stdlib.h>

void	*__real_malloc(size_t size)
{
	return (malloc(size));
}

void	__real_free(void *ptr)
{
	free(ptr);
}
