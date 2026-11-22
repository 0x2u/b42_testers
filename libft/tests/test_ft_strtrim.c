/* ft_strtrim : retire de s1 les caracteres de set au debut et a la fin (seulement) */
#include "tester.h"

int	main(void)
{
	CHECK_STR_FREE(ft_strtrim("  abc  ", " "), "abc");
	CHECK_STR_FREE(ft_strtrim("abc", " "), "abc");
	CHECK_STR_FREE(ft_strtrim("   abc", " "), "abc");
	CHECK_STR_FREE(ft_strtrim("abc   ", " "), "abc");
	/* le milieu n'est pas touche */
	CHECK_STR_FREE(ft_strtrim("  a b  c  ", " "), "a b  c");
	CHECK_STR_FREE(ft_strtrim("xxhixhixx", "x"), "hixhi");
	/* plusieurs caracteres dans set, dans n'importe quel ordre */
	CHECK_STR_FREE(ft_strtrim("abcHELLOcba", "abc"), "HELLO");
	CHECK_STR_FREE(ft_strtrim("cabHELLObac", "abc"), "HELLO");
	CHECK_STR_FREE(ft_strtrim("\t\n hello \n\t", " \t\n"), "hello");
	CHECK_STR_FREE(ft_strtrim("123hello321", "0123456789"), "hello");
	CHECK_STR_FREE(ft_strtrim("ababHELLOabab", "ab"), "HELLO");
	/* debut seulement / fin seulement */
	CHECK_STR_FREE(ft_strtrim("xxhello", "x"), "hello");
	CHECK_STR_FREE(ft_strtrim("helloxx", "x"), "hello");
	/* tout est dans set : chaine vide (pas NULL) */
	CHECK_STR_FREE(ft_strtrim("     ", " "), "");
	CHECK_STR_FREE(ft_strtrim("abcabc", "abc"), "");
	CHECK_STR_FREE(ft_strtrim("a", "a"), "");
	/* s1 vide, set vide, set absent de s1 */
	CHECK_STR_FREE(ft_strtrim("", " "), "");
	CHECK_STR_FREE(ft_strtrim("", ""), "");
	CHECK_STR_FREE(ft_strtrim("  abc  ", ""), "  abc  ");
	CHECK_STR_FREE(ft_strtrim("abc", "xyz"), "abc");
	/* set plus long que s1 */
	CHECK_STR_FREE(ft_strtrim("a", "abcdefghij"), "");
	CHECK_STR_FREE(ft_strtrim("b", "xyz"), "b");
	/* un seul caractere conserve */
	CHECK_STR_FREE(ft_strtrim(" a ", " "), "a");
	CHECK_MALLOC_FAIL(ft_strtrim("  abc  ", " "), free);
	CHECK_MALLOC_FAIL(ft_strtrim("   ", " "), free);
	return (test_end());
}
