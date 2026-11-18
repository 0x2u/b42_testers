/* ************************************************************************** */
/*  tester.h : les outils partages par tous les tests de ft_printf            */
/*                                                                            */
/*  Un test = un fichier tests/test_xxx.c avec un main() qui appelle des      */
/*  CHECK_PRINTF(format, ...) puis `return (test_end());`                     */
/* ************************************************************************** */

#ifndef TESTER_H
# define TESTER_H

# include <errno.h>
# include <limits.h>
# include <stdarg.h>
# include <stdint.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <unistd.h>
# include "ft_printf.h"

/* ------------------------------------------------------------------------- */
/*  Les verifications                                                        */
/* ------------------------------------------------------------------------- */

/* CHECK_PRINTF(fmt, ...)   ft_printf(fmt, ...) doit ecrire exactement la     */
/*                          meme chose que printf(fmt, ...) ET renvoyer la    */
/*                          meme valeur. Les deux sont captures pour comparer.*/
/* CHECK_OUTPUT(appel, "x") ce que `appel` ecrit sur la sortie standard       */
/* CHECK(cond)              la condition doit etre vraie                      */
/* CHECK_INT(a, b)          deux entiers egaux                                */
/* NO_CRASH(appel)          l'appel ne doit pas planter                       */
/* info("c = %d", c)        precise le cas, affiche si le CHECK suivant rate  */

# define OUT_MAX (1 << 20)

# define CHECK_PRINTF(...) \
	do \
	{ \
		static char	want_[OUT_MAX]; \
		int			wret_; \
		int			gret_; \
		wret_ = snprintf(want_, sizeof(want_), __VA_ARGS__); \
		capture_start(); \
		gret_ = ft_printf(__VA_ARGS__); \
		capture_stop(); \
		check_printf(gret_, want_, wret_, #__VA_ARGS__, __FILE__, __LINE__); \
	} while (0)

# define CHECK_OUTPUT(call, want) \
	do \
	{ \
		capture_start(); \
		call; \
		capture_stop(); \
		check_output((want), strlen(want), #call, __FILE__, __LINE__); \
	} while (0)

# define CHECK(cond) \
	check_bool((cond) != 0, #cond, __FILE__, __LINE__)
# define CHECK_INT(got, want) \
	check_int((long long)(got), (long long)(want), #got, __FILE__, __LINE__)
# define NO_CRASH(call) \
	do \
	{ \
		capture_start(); \
		call; \
		capture_stop(); \
		check_bool(1, #call, __FILE__, __LINE__); \
	} while (0)

/* ------------------------------------------------------------------------- */
/*  Etat global : compteurs et contexte                                      */
/* ------------------------------------------------------------------------- */

# define MAX_SHOWN 10

static int	g_checks;
static int	g_fails;
static char	g_info[256];

__attribute__((format(printf, 1, 2)))
static void	info(const char *fmt, ...)
{
	va_list	ap;

	va_start(ap, fmt);
	vsnprintf(g_info, sizeof(g_info), fmt, ap);
	va_end(ap);
}

static int	test_end(void)
{
	if (g_fails > MAX_SHOWN)
		fprintf(stderr, "  ... et %d autres erreurs non affichees\n",
			g_fails - MAX_SHOWN);
	printf("%d/%d\n", g_checks - g_fails, g_checks);
	fflush(stdout);
	return (g_fails != 0);
}

/* ------------------------------------------------------------------------- */
/*  Affichage                                                                */
/* ------------------------------------------------------------------------- */

/* affiche des octets entre guillemets, en echappant ce qui est invisible */
static void	print_bytes(const void *p, size_t n)
{
	const unsigned char	*s = p;
	size_t				i;

	fprintf(stderr, "\"");
	i = 0;
	while (i < n && i < 70)
	{
		if (s[i] == '\n')
			fprintf(stderr, "\\n");
		else if (s[i] == '\t')
			fprintf(stderr, "\\t");
		else if (s[i] == '\\' || s[i] == '"')
			fprintf(stderr, "\\%c", s[i]);
		else if (s[i] >= 32 && s[i] < 127)
			fprintf(stderr, "%c", s[i]);
		else
			fprintf(stderr, "\\x%02x", s[i]);
		i++;
	}
	fprintf(stderr, "%s\"", n > 70 ? "..." : "");
}

static void	print_escaped(const char *s)
{
	while (*s)
	{
		if (*s == '\n')
			fprintf(stderr, "\\n");
		else if (*s == '\t')
			fprintf(stderr, "\\t");
		else if ((unsigned char)*s < 32 || (unsigned char)*s >= 127)
			fprintf(stderr, "\\x%02x", (unsigned char)*s);
		else
			fprintf(stderr, "%c", *s);
		s++;
	}
}

/* ouvre un bloc d'erreur ; renvoie 0 quand on a deja assez affiche */
static int	start_ko(const char *file, int line, const char *expr)
{
	g_fails++;
	if (g_fails > MAX_SHOWN)
		return (0);
	fprintf(stderr, "  \033[31mKO\033[0m %s:%d  ", file, line);
	print_escaped(expr);
	fprintf(stderr, "\n");
	if (g_info[0])
	{
		fprintf(stderr, "       cas      : ");
		print_escaped(g_info);
		fprintf(stderr, "\n");
	}
	return (1);
}

/* ------------------------------------------------------------------------- */
/*  Capture de la sortie standard dans un fichier temporaire                 */
/* ------------------------------------------------------------------------- */

static int	g_tmp = -1;
static int	g_saved = -1;
static char	g_got[OUT_MAX];
static ssize_t	g_got_len;

static void	capture_start(void)
{
	char	path[] = "/tmp/printf_test_XXXXXX";

	fflush(stdout);
	if (g_tmp < 0)
	{
		g_tmp = mkstemp(path);
		if (g_tmp < 0)
		{
			perror("mkstemp");
			exit(2);
		}
		unlink(path);
	}
	if (ftruncate(g_tmp, 0) != 0 || lseek(g_tmp, 0, SEEK_SET) != 0)
		exit(2);
	g_saved = dup(1);
	dup2(g_tmp, 1);
}

static void	capture_stop(void)
{
	off_t	size;

	fflush(stdout);
	dup2(g_saved, 1);
	close(g_saved);
	size = lseek(g_tmp, 0, SEEK_END);
	lseek(g_tmp, 0, SEEK_SET);
	if (size < 0 || size > OUT_MAX)
		size = 0;
	g_got_len = read(g_tmp, g_got, (size_t)size);
	if (g_got_len < 0)
		g_got_len = 0;
}

/* ------------------------------------------------------------------------- */
/*  Les check_xxx appeles par les macros                                     */
/* ------------------------------------------------------------------------- */

static void	check_printf(int gret, const char *want, int wret,
		const char *expr, const char *file, int line)
{
	size_t	wlen;
	int		same_out;
	char	call[300];

	snprintf(call, sizeof(call), "ft_printf(%s)", expr);
	expr = call;
	g_checks++;
	wlen = wret < 0 ? 0 : (size_t)wret;
	same_out = ((size_t)g_got_len == wlen && memcmp(g_got, want, wlen) == 0);
	if ((!same_out || gret != wret) && start_ko(file, line, expr))
	{
		fprintf(stderr, "       obtenu   : ");
		print_bytes(g_got, (size_t)g_got_len);
		fprintf(stderr, "  (%zd octets ecrits, retour %d)\n", g_got_len, gret);
		fprintf(stderr, "       attendu  : ");
		print_bytes(want, wlen);
		fprintf(stderr, "  (%zu octets ecrits, retour %d)\n", wlen, wret);
		if (same_out)
			fprintf(stderr, "       -> l'affichage est bon, "
				"c'est la valeur de retour qui est fausse\n");
	}
	g_info[0] = '\0';
}

static void	check_output(const char *want, size_t n, const char *expr,
		const char *file, int line)
{
	g_checks++;
	if (((size_t)g_got_len != n || memcmp(g_got, want, n) != 0)
		&& start_ko(file, line, expr))
	{
		fprintf(stderr, "       obtenu   : ");
		print_bytes(g_got, (size_t)g_got_len);
		fprintf(stderr, "\n       attendu  : ");
		print_bytes(want, n);
		fprintf(stderr, "\n");
	}
	g_info[0] = '\0';
}

static void	check_bool(int ok, const char *expr, const char *file, int line)
{
	g_checks++;
	if (!ok)
		start_ko(file, line, expr);
	g_info[0] = '\0';
}

static void	check_int(long long got, long long want, const char *expr,
		const char *file, int line)
{
	g_checks++;
	if (got != want && start_ko(file, line, expr))
		fprintf(stderr, "       obtenu   : %lld\n       attendu  : %lld\n",
			got, want);
	g_info[0] = '\0';
}

/* petit generateur pseudo-aleatoire (reproductible d'un lancement a l'autre) */
static unsigned int	g_seed = 42;

static unsigned int	rnd(void)
{
	g_seed = g_seed * 1103515245u + 12345u;
	return ((g_seed >> 1) ^ (g_seed << 15));
}

#endif
