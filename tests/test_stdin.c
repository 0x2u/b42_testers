/* entree standard : get_next_line(0), redirigee depuis un fichier */
#include "tester.h"

#define S(str) str, sizeof(str) - 1

static void	stdin_with(const char *content, size_t n, const char *label)
{
	int	fd;

	fd = file_with(content, n);
	dup2(fd, 0);
	close(fd);
	info("stdin : %s", label);
	CHECK_FD(0, content, n);
}

int	main(void)
{
	stdin_with(S("hello\nworld\n"), "deux lignes");
	stdin_with(S("pas de newline a la fin"), "pas de \\n final");
	stdin_with(S("\n\n\n"), "lignes vides");
	stdin_with(S(""), "vide");
	stdin_with(S("1\n22\n333\n4444\n55555\n666666\n7777777\n88888888\n"),
		"lignes de plus en plus longues");
	return (test_end());
}
