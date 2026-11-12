/* ft_atoi : meme resultat que atoi (espaces, signe, chiffres, puis stop) */
#include "tester.h"

int	main(void)
{
	const char	*cases[] = {"0", "1", "42", "-42", "+42", "00042", "-0", "+0",
		"1234", "12 345", "test 123", "", " ", "123test", "-12124", "--123",
		"++1", "+-1", "-+1", "12-2", "- 1", "+ 1", " 42", "   \t\n\v\f\r 42",
		"\t-42abc", "\n\n+7", "2147483647", "-2147483648", "0000000000012",
		"\xc3\xa9" "12", "1\0002"};
	size_t		i;

	i = 0;
	while (i < sizeof(cases) / sizeof(cases[0]))
	{
		info("s = \"%s\"", cases[i]);
		CHECK_INT(ft_atoi(cases[i]), atoi(cases[i]));
		i++;
	}
	return (test_end());
}
