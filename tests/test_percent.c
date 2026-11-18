/* %% : un seul '%' affiche, compte pour 1 dans le retour */
#include "tester.h"

int	main(void)
{
	CHECK_PRINTF("%%");
	CHECK_PRINTF("%%%%");
	CHECK_PRINTF("%%%%%%");
	CHECK_PRINTF("100%%");
	CHECK_PRINTF("%% debut");
	CHECK_PRINTF("au %% milieu");
	CHECK_PRINTF("%%d %%s %%c");
	CHECK_PRINTF("%%%d", 42);
	CHECK_PRINTF("%d%%", 42);
	CHECK_PRINTF("%%%s%%", "x");
	CHECK_PRINTF("%%%c%%", 'y');
	return (test_end());
}
