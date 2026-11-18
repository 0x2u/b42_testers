/* %p : adresse en hexa avec 0x, NULL -> "(nil)" comme printf de la glibc */
#include "tester.h"

int	main(void)
{
	int			x;
	static int	s;
	char		*heap;
	void		*p;
	int			i;

	heap = malloc(1);
	CHECK_PRINTF("%p", (void *)&x);
	CHECK_PRINTF("%p", (void *)&s);
	CHECK_PRINTF("%p", (void *)heap);
	CHECK_PRINTF("%p", (void *)main);
	CHECK_PRINTF("%p", NULL);
	CHECK_PRINTF("[%p] [%p]", NULL, NULL);
	CHECK_PRINTF("%p", (void *)1);
	CHECK_PRINTF("%p", (void *)15);
	CHECK_PRINTF("%p", (void *)16);
	CHECK_PRINTF("%p", (void *)255);
	CHECK_PRINTF("%p", (void *)0xdeadbeef);
	CHECK_PRINTF("%p", (void *)INT_MAX);
	CHECK_PRINTF("%p", (void *)(uintptr_t)UINT_MAX);
	CHECK_PRINTF("%p", (void *)(uintptr_t)LONG_MAX);
	CHECK_PRINTF("%p", (void *)(uintptr_t)LONG_MIN);
	CHECK_PRINTF("%p", (void *)(uintptr_t)ULONG_MAX);
	CHECK_PRINTF("%p", (void *)-1);
	CHECK_PRINTF("%p %p", (void *)&x, (void *)heap);
	i = 0;
	while (i < 2000)
	{
		p = (void *)(((uintptr_t)rnd() << 32) | rnd());
		info("p = 0x%lx", (unsigned long)p);
		CHECK_PRINTF("%p", p);
		i++;
	}
	free(heap);
	return (test_end());
}
