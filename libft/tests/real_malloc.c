/* macOS : pas de -Wl,--wrap. Les .c sont compiles avec -Dmalloc=__wrap_malloc ; ce fichier (sans ce define) donne le vrai malloc. */
#include <stdlib.h>

void	*__real_malloc(size_t size)
{
	return (malloc(size));
}
