/* ************************************************************************** */
/*  tester.h : les quelques outils partages par tous les tests                */
/*                                                                            */
/*  Un test = un fichier tests/test_ft_xxx.c avec un main() qui appelle des   */
/*  CHECK_xxx(obtenu, attendu) puis `return (test_end());`                    */
/* ************************************************************************** */

#ifndef TESTER_H
# define TESTER_H

# include <ctype.h>
# ifdef __APPLE__
#  include <string.h>
# elif defined(B42_NO_BSD)
#  include <string.h>
# else
#  include <bsd/string.h>
# endif
# include <fcntl.h>
# include <limits.h>
# include <stdarg.h>
# include <stdint.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <strings.h>
# include <sys/stat.h>
# include <unistd.h>
/* libbsd absente (PC de 42) : run_tests.sh compile tests/bsd_ref.c avec -DB42_NO_BSD, les versions de reference BSD sont alors celles-la */
# ifdef B42_NO_BSD
size_t	b42_strlcpy(char *dst, const char *src, size_t siz);
size_t	b42_strlcat(char *dst, const char *src, size_t siz);
char	*b42_strnstr(const char *big, const char *little, size_t len);
#  define strlcpy b42_strlcpy
#  define strlcat b42_strlcat
#  define strnstr b42_strnstr
# endif
# include "libft.h"

/* ------------------------------------------------------------------------- */
/*  Les verifications                                                        */
/* ------------------------------------------------------------------------- */

/* CHECK(cond)              la condition doit etre vraie                      */
/* CHECK_INT(a, b)          deux entiers egaux (int, size_t, char...)         */
/* CHECK_SIGN(a, b)         meme signe (<0, 0, >0) : pour strncmp / memcmp    */
/* CHECK_PTR(a, b)          deux pointeurs egaux                              */
/* CHECK_STR(a, b)          deux chaines egales (NULL accepte des 2 cotes)    */
/* CHECK_STR_FREE(a, b)     pareil, puis free(a) : pour les fonctions malloc  */
/* CHECK_MEM(a, b, n)       n octets identiques                               */
/* CHECK_SPLIT(a, "x", ..., NULL)  tableau de ft_split, puis le libere        */
/* CHECK_OUTPUT(appel, "x") ce que l'appel ecrit dans `fd` (un fichier temp)  */
/* CHECK_OUTPUT_N(appel, octets, n)   idem avec des octets bruts              */
/* CHECK_MALLOC_FAIL(appel, free)  fait echouer chaque malloc de l'appel      */
/* NO_CRASH(appel)         l'appel ne doit pas planter (rien d'autre verifie)   */
/* NO_CRASH_FREE(appel)    pareil, et libere le resultat (malloc ou NULL)      */
/* info("c = %d", c)        precise le cas, affiche si le CHECK suivant rate  */

# define CHECK(cond) \
	check_bool((cond) != 0, #cond, __FILE__, __LINE__)
# define CHECK_INT(got, want) \
	check_int((long long)(got), (long long)(want), #got, __FILE__, __LINE__)
# define CHECK_SIGN(got, want) \
	check_sign((long long)(got), (long long)(want), #got, __FILE__, __LINE__)
# define CHECK_PTR(got, want) \
	check_ptr((const void *)(got), (const void *)(want), #got, \
		__FILE__, __LINE__)
# define CHECK_STR(got, want) \
	check_str((const char *)(got), (const char *)(want), #got, \
		__FILE__, __LINE__)
# define CHECK_STR_FREE(got, want) \
	check_str_free((char *)(got), (const char *)(want), #got, \
		__FILE__, __LINE__)
# define CHECK_MEM(got, want, n) \
	check_mem((const void *)(got), (const void *)(want), (size_t)(n), \
		#got, __FILE__, __LINE__)
# define CHECK_SPLIT(got, ...) \
	check_split((char **)(got), #got, __FILE__, __LINE__, __VA_ARGS__)

# define CHECK_OUTPUT_N(call, want, n) \
	do \
	{ \
		int	fd = tmp_open(); \
		call; \
		check_output(fd, (want), (size_t)(n), #call, __FILE__, __LINE__); \
		close(fd); \
	} while (0)
# define CHECK_OUTPUT(call, want) \
	CHECK_OUTPUT_N(call, want, strlen(want))

# define NO_CRASH(call) \
	do \
	{ \
		call; \
		check_bool(1, #call, __FILE__, __LINE__); \
	} while (0)
# define NO_CRASH_FREE(call) \
	do \
	{ \
		free((void *)(call)); \
		check_bool(1, #call, __FILE__, __LINE__); \
	} while (0)

/*
** Appelle `call` en faisant echouer le 1er malloc, puis le 2e, puis le 3e...
** jusqu'a ce que `call` n'en fasse plus assez pour etre touchee.
** Quand un malloc echoue, `call` doit renvoyer NULL (et ne rien fuiter :
** c'est ASan/LSan qui le verifie en fin de programme).
** `release` libere le resultat quand il n'est pas NULL (free, free_split...).
*/
# define CHECK_MALLOC_FAIL(call, release) \
	do \
	{ \
		int		k_; \
		void	*res_; \
		k_ = 1; \
		while (k_ < 1000) \
		{ \
			malloc_fail_at(k_); \
			res_ = (void *)(call); \
			if (!malloc_disarm()) \
			{ \
				release(res_); \
				break ; \
			} \
			info("le malloc numero %d echoue", k_); \
			check_bool(res_ == NULL, #call " doit renvoyer NULL", \
				__FILE__, __LINE__); \
			release(res_); \
			k_++; \
		} \
	} while (0)

/* ------------------------------------------------------------------------- */
/*  Etat global : compteurs et contexte                                      */
/* ------------------------------------------------------------------------- */

static int	g_checks;
static int	g_fails;
static int	g_max_shown = 3;
static char	g_info[256];

/* nombre d'erreurs detaillees par test : 3 par defaut, B42_MAX_SHOWN=n pour changer (run_tests.sh -v : 8) */
__attribute__((constructor))
static void	tester_init(void)
{
	const char	*v = getenv("B42_MAX_SHOWN");

	if (v != NULL && atoi(v) > 0)
		g_max_shown = atoi(v);
}

__attribute__((format(printf, 1, 2)))
static void	info(const char *fmt, ...)
{
	va_list	ap;

	va_start(ap, fmt);
	vsnprintf(g_info, sizeof(g_info), fmt, ap);
	va_end(ap);
}

static int	leak_check(void); /* definie plus bas, avec les wrappers de malloc */

static int	test_end(void)
{
	int	leak;

	if (g_fails > g_max_shown)
		fprintf(stderr, "  ... et %d autres verifications KO (non detaillees)\n",
			g_fails - g_max_shown);
	leak = (g_fails == 0 && leak_check());
	printf("%d/%d\n", g_checks - g_fails, g_checks);
	fflush(stdout);
	if (leak)
		return (42);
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

	if (p == NULL)
	{
		fprintf(stderr, "NULL");
		return ;
	}
	fprintf(stderr, "\"");
	i = 0;
	while (i < n && i < 60)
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
	fprintf(stderr, "%s\"", n > 60 ? "..." : "");
}

static void	print_str(const char *s)
{
	if (s == NULL)
		print_bytes(NULL, 0);
	else
		print_bytes(s, strlen(s));
}

/* affiche un texte en rendant visibles \n, \t et les octets non imprimables */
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
	if (g_fails > g_max_shown)
		return (0);
	fprintf(stderr, "  \033[31mKO\033[0m %s:%d  %s\n", file, line, expr);
	if (g_info[0])
	{
		fprintf(stderr, "       cas      : ");
		print_escaped(g_info);
		fprintf(stderr, "\n");
	}
	return (1);
}

/* ------------------------------------------------------------------------- */
/*  Les check_xxx appeles par les macros                                     */
/* ------------------------------------------------------------------------- */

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

static void	check_sign(long long got, long long want, const char *expr,
		const char *file, int line)
{
	g_checks++;
	if (((got > 0) - (got < 0)) != ((want > 0) - (want < 0))
		&& start_ko(file, line, expr))
		fprintf(stderr, "       obtenu   : %lld\n"
			"       attendu  : %lld (seul le signe compte)\n", got, want);
	g_info[0] = '\0';
}

static void	check_ptr(const void *got, const void *want, const char *expr,
		const char *file, int line)
{
	g_checks++;
	if (got != want && start_ko(file, line, expr))
	{
		fprintf(stderr, "       obtenu   : %p\n       attendu  : %p\n",
			got, want);
		if (got != NULL && want != NULL)
			fprintf(stderr, "       (obtenu = attendu %+td octets)\n",
				(const char *)got - (const char *)want);
	}
	g_info[0] = '\0';
}

static void	check_str(const char *got, const char *want, const char *expr,
		const char *file, int line)
{
	int	same;

	g_checks++;
	same = (got == NULL && want == NULL)
		|| (got != NULL && want != NULL && strcmp(got, want) == 0);
	if (!same && start_ko(file, line, expr))
	{
		fprintf(stderr, "       obtenu   : ");
		print_str(got);
		fprintf(stderr, "\n       attendu  : ");
		print_str(want);
		fprintf(stderr, "\n");
	}
	g_info[0] = '\0';
}

static void	check_str_free(char *got, const char *want, const char *expr,
		const char *file, int line)
{
	check_str(got, want, expr, file, line);
	free(got);
}

static void	check_mem(const void *got, const void *want, size_t n,
		const char *expr, const char *file, int line)
{
	size_t	i;

	g_checks++;
	if (got == NULL || memcmp(got, want, n) != 0)
	{
		if (start_ko(file, line, expr))
		{
			fprintf(stderr, "       obtenu   : ");
			print_bytes(got, n);
			fprintf(stderr, "\n       attendu  : ");
			print_bytes(want, n);
			i = 0;
			while (got != NULL && ((unsigned char *)got)[i]
				== ((unsigned char *)want)[i])
				i++;
			if (got != NULL)
				fprintf(stderr, "\n       1er ecart a l'octet %zu", i);
			fprintf(stderr, "\n");
		}
	}
	g_info[0] = '\0';
}

/* libere un tableau renvoye par ft_split (NULL accepte) */
static void	free_split(void *tab)
{
	char	**t = tab;
	size_t	i;

	if (t == NULL)
		return ;
	i = 0;
	while (t[i] != NULL)
		free(t[i++]);
	free(t);
}

/* affiche une liste de mots (tableau termine par NULL) : "a", "b", NULL */
static void	print_words(char **t)
{
	size_t	i;

	if (t == NULL)
	{
		fprintf(stderr, "NULL");
		return ;
	}
	i = 0;
	while (t[i] != NULL && i < 20)
	{
		print_str(t[i++]);
		fprintf(stderr, ", ");
	}
	fprintf(stderr, t[i] == NULL ? "NULL" : "...");
}

/* ... : les mots attendus, termines par NULL */
static void	check_split(char **got, const char *expr, const char *file,
		int line, ...)
{
	va_list		ap;
	va_list		ap2;
	const char	*want;
	size_t		i;
	int			ok;

	g_checks++;
	ok = (got != NULL);
	i = 0;
	va_start(ap, line);
	va_copy(ap2, ap);
	while (ok)
	{
		want = va_arg(ap, const char *);
		if (got[i] == NULL || want == NULL)
		{
			ok = (got[i] == want);
			break ;
		}
		ok = (strcmp(got[i], want) == 0);
		i++;
	}
	va_end(ap);
	if (!ok && start_ko(file, line, expr))
	{
		fprintf(stderr, "       obtenu   : ");
		print_words(got);
		fprintf(stderr, "\n       attendu  : ");
		while ((want = va_arg(ap2, const char *)) != NULL)
		{
			print_str(want);
			fprintf(stderr, ", ");
		}
		fprintf(stderr, "NULL\n");
	}
	va_end(ap2);
	free_split(got);
	g_info[0] = '\0';
}

/* ------------------------------------------------------------------------- */
/*  Fichier temporaire : pour tester les ft_put*_fd                          */
/* ------------------------------------------------------------------------- */

static int	tmp_open(void)
{
	char	path[] = "/tmp/libft_test_XXXXXX";
	int		fd;

	fd = mkstemp(path);
	if (fd < 0)
	{
		perror("mkstemp");
		exit(2);
	}
	unlink(path);
	return (fd);
}

static void	check_output(int fd, const void *want, size_t n, const char *expr,
		const char *file, int line)
{
	static char	buf[1 << 20];
	ssize_t		size;

	size = lseek(fd, 0, SEEK_END);
	lseek(fd, 0, SEEK_SET);
	if (size < 0 || (size_t)size > sizeof(buf))
		size = 0;
	if (read(fd, buf, (size_t)size) != size)
		size = 0;
	g_checks++;
	if ((size_t)size != n || memcmp(buf, want, n) != 0)
	{
		if (start_ko(file, line, expr))
		{
			fprintf(stderr, "       obtenu   : ");
			print_bytes(buf, (size_t)size);
			fprintf(stderr, "  (%zd octets ecrits)\n", size);
			fprintf(stderr, "       attendu  : ");
			print_bytes(want, n);
			fprintf(stderr, "  (%zu octets)\n", n);
		}
	}
	g_info[0] = '\0';
}

/* ------------------------------------------------------------------------- */
/*  Faire echouer malloc                                                     */
/*                                                                           */
/*  Le Makefile/script lie avec -Wl,--wrap=malloc : tous les appels a malloc  */
/*  de libft (et des tests) passent par __wrap_malloc ci-dessous.             */
/* ------------------------------------------------------------------------- */

void		*__real_malloc(size_t size);

/*
** macOS : ASan n'y detecte pas les fuites (LeakSanitizer absent). On compte donc nous-memes : __wrap_malloc note chaque bloc
** (et la fonction qui l'a demande), __wrap_free l'oublie, et test_end() signale ceux qui restent. Les blocs qui ne viennent pas
** de malloc (strdup de la libc...) ne sont pas suivis, leur free est ignore.
*/
# ifdef __APPLE__
#  include <dlfcn.h>
#  define LIVE_SLOTS 65536
#  define TOMB ((void *)1)

void		__real_free(void *ptr);

static void	*g_live[LIVE_SLOTS];
static void	*g_live_from[LIVE_SLOTS];

static size_t	live_next(size_t i)
{
	return ((i + 1) & (LIVE_SLOTS - 1));
}

static void	live_add(void *p, void *from)
{
	size_t	i;
	size_t	n;

	i = ((uintptr_t)p >> 4) & (LIVE_SLOTS - 1);
	n = 0;
	while (n++ < LIVE_SLOTS)
	{
		if (g_live[i] == NULL || g_live[i] == TOMB)
		{
			g_live[i] = p;
			g_live_from[i] = from;
			return ;
		}
		i = live_next(i);
	}
}

static void	live_del(void *p)
{
	size_t	i;
	size_t	n;

	i = ((uintptr_t)p >> 4) & (LIVE_SLOTS - 1);
	n = 0;
	while (n++ < LIVE_SLOTS && g_live[i] != NULL)
	{
		if (g_live[i] == p)
		{
			g_live[i] = TOMB;
			return ;
		}
		i = live_next(i);
	}
}

void	__wrap_free(void *ptr)
{
	if (ptr != NULL)
		live_del(ptr);
	__real_free(ptr);
}

/* nombre de blocs jamais liberes ; *from = qui a alloue le premier */
static int	live_count(void **from)
{
	size_t	i;
	int		n;

	n = 0;
	i = 0;
	while (i < LIVE_SLOTS)
	{
		if (g_live[i] != NULL && g_live[i] != TOMB && n++ == 0)
			*from = g_live_from[i];
		i++;
	}
	return (n);
}
# endif

static int	g_fail_at;
static int	g_malloc_calls;
static int	g_malloc_failed;

# ifdef __APPLE__
static void	*track_malloc(void *p, void *from)
{
	if (p != NULL)
		live_add(p, from);
	return (p);
}
# else
#  define track_malloc(p, from) (p)
# endif

void	*__wrap_malloc(size_t size)
{
	if (g_fail_at > 0)
	{
		g_malloc_calls++;
		if (g_malloc_calls == g_fail_at)
		{
			g_malloc_failed = 1;
			return (NULL);
		}
	}
	return (track_malloc(__real_malloc(size), __builtin_return_address(0)));
}

/* le n-ieme malloc a partir de maintenant renverra NULL */
static void	malloc_fail_at(int n)
{
	g_fail_at = n;
	g_malloc_calls = 0;
	g_malloc_failed = 0;
}

/* arrete l'injection ; renvoie 1 si un malloc a bien ete mis en echec */
static int	malloc_disarm(void)
{
	g_fail_at = 0;
	return (g_malloc_failed);
}

/* macOS : 1 si des blocs de malloc n'ont jamais ete liberes (sur Linux, c'est LeakSanitizer qui s'en charge) */
static int	leak_check(void)
{
# ifdef __APPLE__
	void	*from;
	Dl_info	dl;
	int		n;

	from = NULL;
	n = live_count(&from);
	if (n == 0)
		return (0);
	fprintf(stderr, "  fuite    : %d bloc(s) alloue(s) avec malloc et jamais libere(s)\n", n);
	if (dladdr(from, &dl) && dl.dli_sname != NULL && strncmp(dl.dli_sname, "ft_", 3) == 0)
		fprintf(stderr, "             par exemple alloue dans %s\n", dl.dli_sname);
	else if (dladdr(from, &dl) && dl.dli_sname != NULL)
		fprintf(stderr, "             par exemple alloue dans %s (fonction du test ou helper : ce que ta fonction devait liberer ?)\n",
			dl.dli_sname);
	return (1);
# else
	return (0);
# endif
}

#endif
