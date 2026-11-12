/* ft_calloc : memoire a 0, pointeur valide meme pour 0, NULL si nmemb * size deborde */
#include "tester.h"

int	main(void)
{
	size_t	counts[] = {1, 10, 100, 3, 1000, 7};
	size_t	sizes[] = {1, 4, 1, 8, 4, 1};
	char	*zeros;
	char	*p;
	char	*q;
	size_t	i;

	zeros = calloc(4096, 1);
	i = 0;
	while (i < sizeof(counts) / sizeof(counts[0]))
	{
		p = ft_calloc(counts[i], sizes[i]);
		info("nmemb = %zu, size = %zu", counts[i], sizes[i]);
		CHECK_MEM(p, zeros, counts[i] * sizes[i]);
		free(p);
		i++;
	}
	/* 0 : un pointeur unique, que free accepte */
	p = ft_calloc(0, 0);
	q = ft_calloc(0, 0);
	CHECK(p != NULL && q != NULL && p != q);
	free(p);
	free(q);
	p = ft_calloc(0, 5);
	CHECK(p != NULL);
	free(p);
	p = ft_calloc(5, 0);
	CHECK(p != NULL);
	free(p);
	/* debordement : le produit "boucle" sur 2 (ou sur SIZE_MAX - 1) */
	p = ft_calloc(SIZE_MAX / 2 + 2, 2);
	CHECK_PTR(p, NULL);
	free(p);
	p = ft_calloc(2, SIZE_MAX / 2 + 2);
	CHECK_PTR(p, NULL);
	free(p);
	p = ft_calloc(SIZE_MAX, SIZE_MAX);
	CHECK_PTR(p, NULL);
	free(p);
	CHECK_MALLOC_FAIL(ft_calloc(5, 4), free);
	free(zeros);
	return (test_end());
}
