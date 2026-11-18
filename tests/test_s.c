/* %s : chaines vides, longues, octets > 127, et NULL ("(null)" comme printf) */
#include "tester.h"

int	main(void)
{
	static char	big[20001];
	char		*null;
	char		bytes[3];

	null = NULL;
	bytes[0] = (char)200;
	bytes[1] = (char)255;
	bytes[2] = '\0';
	CHECK_PRINTF("%s", "hello");
	CHECK_PRINTF("%s", "");
	CHECK_PRINTF("[%s]", "");
	CHECK_PRINTF("%s%s", "", "");
	CHECK_PRINTF("%s", " ");
	CHECK_PRINTF("%s", "a");
	CHECK_PRINTF("%s", "hello world, how are you ?");
	CHECK_PRINTF("%s", "tab\there\nnewline");
	CHECK_PRINTF("%s", "%d %s %%");
	CHECK_PRINTF("%s", bytes);
	CHECK_PRINTF("%s %s %s", "un", "deux", "trois");
	CHECK_PRINTF("debut %s milieu %s fin", "A", "B");
	memset(big, 'x', sizeof(big) - 1);
	CHECK_PRINTF("%s", big);
	CHECK_PRINTF("%s|%s", big, big);
	/* NULL : printf de la glibc affiche "(null)" */
	CHECK_PRINTF("%s", null);
	CHECK_PRINTF("[%s] [%s]", null, "ok");
	return (test_end());
}
