/* ft_strjoin : s1 suivie de s2, dans une nouvelle chaine */
#include "tester.h"

int	main(void)
{
	char	*a;
	char	*b;
	char	*want;

	CHECK_STR_FREE(ft_strjoin("hello", " world"), "hello world");
	CHECK_STR_FREE(ft_strjoin("a", "b"), "ab");
	CHECK_STR_FREE(ft_strjoin("abc", ""), "abc");
	CHECK_STR_FREE(ft_strjoin("", "abc"), "abc");
	CHECK_STR_FREE(ft_strjoin("", ""), "");
	CHECK_STR_FREE(ft_strjoin("tab\t", "\nnewline"), "tab\t\nnewline");
	CHECK_STR_FREE(ft_strjoin("\xc3\xa9", "\xff"), "\xc3\xa9\xff");
	/* grandes chaines */
	a = malloc(50001);
	b = malloc(50001);
	want = malloc(100001);
	memset(a, 'a', 50000);
	memset(b, 'b', 50000);
	a[50000] = '\0';
	b[50000] = '\0';
	memset(want, 'a', 50000);
	memset(want + 50000, 'b', 50000);
	want[100000] = '\0';
	CHECK_STR_FREE(ft_strjoin(a, b), want);
	free(a);
	free(b);
	free(want);
	CHECK_MALLOC_FAIL(ft_strjoin("hello", " world"), free);
	return (test_end());
}
