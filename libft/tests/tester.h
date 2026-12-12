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
# include <time.h>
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
			ev_inject(k_); \
			info("le malloc numero %d echoue", k_); \
			check_bool_gw(res_ == NULL, #call " doit renvoyer NULL", \
				__FILE__, __LINE__, res_ == NULL ? "NULL" : "pas NULL", "NULL"); \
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

/* evenements pour b42ui (ui/PROTOCOL.md) : seulement quand run_tests.sh a defini B42_EVENTS et B42_UNIT */
static int			g_ev_fd = -1;
static char			g_ev_unit[48];
static int			g_ev_cut;
static int			g_ev_pending;
static size_t		g_ev_len;
static char			g_ev_line[1000];
static char			g_val[2][168];
static int			g_ko_sent;
static long long	g_ev_t_check = -1;
static long long	g_ev_t_inject = -1;
# ifdef B42_COV_BUILD
/* build de couverture (run_tests.sh, B42_EVENTS defini) : libgcov, et on s'arrete a la 1re verification KO */
void				__gcov_reset(void);
void				__gcov_dump(void);
static int			g_cov;
# endif

/* nombre d'erreurs detaillees par test : 3 par defaut, B42_MAX_SHOWN=n pour changer (run_tests.sh -v : 8) */
__attribute__((constructor))
static void	tester_init(void)
{
	const char	*v = getenv("B42_MAX_SHOWN");
	const char	*file;
	const char	*unit;
	size_t		i;

	if (v != NULL && atoi(v) > 0)
		g_max_shown = atoi(v);
	file = getenv("B42_EVENTS");
	unit = getenv("B42_UNIT");
	if (file != NULL && *file && unit != NULL && *unit)
	{
		i = 0;
		while (*unit && i < sizeof(g_ev_unit) - 1)
		{
			if (isalnum((unsigned char)*unit) || strchr("_@.-", *unit))
				g_ev_unit[i++] = *unit;
			unit++;
		}
		g_ev_fd = open(file, O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0644);
	}
# ifdef B42_COV_BUILD
	v = getenv("B42_COV");
	g_cov = (v != NULL && *v);
# endif
}

__attribute__((format(printf, 1, 2)))
static void	info(const char *fmt, ...)
{
	va_list	ap;

	va_start(ap, fmt);
	vsnprintf(g_info, sizeof(g_info), fmt, ap);
	va_end(ap);
}

/* ------------------------------------------------------------------------- */
/*  Evenements (ui/PROTOCOL.md) : une ligne = un write() en O_APPEND          */
/* ------------------------------------------------------------------------- */

/* un octet echappe a la C : \n \t \r \\ \" \xNN ; renvoie la longueur */
static size_t	ev_char(char *t, unsigned char c)
{
	static const char	hex[] = "0123456789abcdef";

	if (c == '\n' || c == '\t' || c == '\r' || c == '\\' || c == '"')
	{
		t[0] = '\\';
		t[1] = (char)c;
		if (c == '\n')
			t[1] = 'n';
		else if (c == '\t')
			t[1] = 't';
		else if (c == '\r')
			t[1] = 'r';
		return (2);
	}
	if (c >= 32 && c < 127)
	{
		t[0] = (char)c;
		return (1);
	}
	t[0] = '\\';
	t[1] = 'x';
	t[2] = hex[c >> 4];
	t[3] = hex[c & 15];
	return (4);
}

/* ajoute n octets de s (echappes) a dst a partir de pos, sans depasser lim ; g_ev_cut = 1 quand ca ne rentre plus */
static size_t	ev_esc(char *dst, size_t pos, const char *s, size_t n, size_t lim)
{
	char	t[4];
	size_t	l;
	size_t	i;

	i = 0;
	while (i < n && !g_ev_cut)
	{
		l = ev_char(t, (unsigned char)s[i++]);
		if (pos + l > lim)
			g_ev_cut = 1;
		else
		{
			memcpy(dst + pos, t, l);
			pos += l;
		}
	}
	return (pos);
}

/* obtenu (w = 0) ou attendu (w = 1) de la verification en cours */
static void	ev_set(int w, const char *s, size_t n)
{
	g_ev_cut = 0;
	g_val[w][ev_esc(g_val[w], 0, s, n, 160)] = '\0';
}

static void	ev_set_str(int w, const char *s)
{
	if (s == NULL)
		ev_set(w, "NULL", 4);
	else
		ev_set(w, s, strlen(s));
}

static void	ev_set_mem(int w, const void *p, size_t n)
{
	if (p == NULL)
		ev_set(w, "NULL", 4);
	else
		ev_set(w, p, n);
}

static void	ev_set_ll(int w, long long v)
{
	char	t[32];

	snprintf(t, sizeof(t), "%lld", v);
	ev_set(w, t, strlen(t));
}

static void	ev_set_ptr(int w, const void *p)
{
	char	t[32];

	if (p == NULL)
		snprintf(t, sizeof(t), "NULL");
	else
		snprintf(t, sizeof(t), "%p", p);
	ev_set(w, t, strlen(t));
}

/* un mot d'une liste : "mot" ou NULL */
static size_t	ev_word(char *dst, size_t pos, const char *s)
{
	if (s == NULL)
		return (ev_esc(dst, pos, "NULL", 4, 160));
	pos = ev_esc(dst, pos, "\"", 1, 160);
	pos = ev_esc(dst, pos, s, strlen(s), 160);
	return (ev_esc(dst, pos, "\"", 1, 160));
}

/* une liste de mots termine par NULL (ft_split) : "a", "b", NULL */
static void	ev_set_words(int w, char **t)
{
	size_t	pos;
	size_t	i;

	g_ev_cut = 0;
	pos = 0;
	i = 0;
	while (t != NULL && !g_ev_cut)
	{
		pos = ev_word(g_val[w], pos, t[i]);
		if (t[i++] == NULL)
			break ;
		pos = ev_esc(g_val[w], pos, ", ", 2, 160);
	}
	if (t == NULL)
		pos = ev_word(g_val[w], pos, NULL);
	g_val[w][pos] = '\0';
}

static void	ev_set_words_va(int w, va_list ap)
{
	const char	*s;
	size_t		pos;

	g_ev_cut = 0;
	pos = 0;
	while (!g_ev_cut)
	{
		s = va_arg(ap, const char *);
		pos = ev_word(g_val[w], pos, s);
		if (s == NULL)
			break ;
		pos = ev_esc(g_val[w], pos, ", ", 2, 160);
	}
	g_val[w][pos] = '\0';
}

/* ajoute un champ texte (echappe, 160 octets au plus, "-" si vide) */
static size_t	ev_field(char *line, size_t pos, const char *s, size_t n)
{
	size_t	start;

	line[pos++] = '\t';
	start = pos;
	g_ev_cut = 0;
	pos = ev_esc(line, pos, s, n, pos + 160);
	if (pos == start)
		line[pos++] = '-';
	return (pos);
}

/* ajoute obtenu / attendu (deja echappes dans g_val) */
static size_t	ev_raw(char *line, size_t pos, const char *v)
{
	line[pos++] = '\t';
	if (*v == '\0')
		line[pos++] = '-';
	while (*v)
		line[pos++] = *v++;
	return (pos);
}

static void	ev_write(char *line, size_t len)
{
	line[len++] = '\n';
	if (write(g_ev_fd, line, len) < 0)
		g_ev_fd = -1;
}

static long long	ev_now(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ((long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

/* ko valeur : la 1re verification qui rate (seule, run_tests.sh complete pour les autres causes) */
static void	ev_ko(const char *file, int line, const char *expr)
{
	char	buf[1000];
	size_t	pos;

	pos = (size_t)snprintf(buf, 64, "ko\t%s", g_ev_unit);
	pos = ev_field(buf, pos, file, strlen(file));
	pos += (size_t)snprintf(buf + pos, 16, "\t%d", line);
	pos = ev_field(buf, pos, expr, strlen(expr));
	pos = ev_raw(buf, pos, g_val[0]);
	pos = ev_raw(buf, pos, g_val[1]);
	memcpy(buf + pos, "\tvalue\t-\t0\t0\t-", 14);
	ev_write(buf, pos + 14);
}

/*
** Evenement check : au plus un par 40 ms (le premier, le dernier et la 1re erreur toujours).
** La ligne est preparee a chaque verification ; si elle n'est pas ecrite tout de suite elle reste en attente
** (ecrite par test_end() si c'etait la derniere, ecrasee sinon).
*/
static void	ev_check(int ok, const char *file, int line, const char *expr)
{
	long long	now;
	int			first_ko;
	size_t		pos;

	pos = (size_t)snprintf(g_ev_line, 100, "check\t%s\t%d\t0", g_ev_unit, g_checks);
	pos = ev_field(g_ev_line, pos, file, strlen(file));
	pos += (size_t)snprintf(g_ev_line + pos, 16, "\t%d", line);
	pos = ev_field(g_ev_line, pos, expr, strlen(expr));
	pos = ev_raw(g_ev_line, pos, g_val[0]);
	pos = ev_raw(g_ev_line, pos, g_val[1]);
	g_ev_len = ev_field(g_ev_line, pos, g_info, strlen(g_info));
	first_ko = (!ok && !g_ko_sent);
	now = ev_now();
	if (first_ko || g_ev_t_check < 0 || now - g_ev_t_check >= 40)
	{
		ev_write(g_ev_line, g_ev_len);
		g_ev_pending = 0;
		g_ev_t_check = now;
	}
	else
		g_ev_pending = 1;
	if (first_ko)
	{
		g_ko_sent = 1;
		ev_ko(file, line, expr);
	}
}

/* CHECK_MALLOC_FAIL : le k-ieme malloc va echouer (au plus un evenement par 40 ms ; le nombre total d'appels est inconnu : 0) */
static void	ev_inject(int k)
{
	char		line[100];
	long long	now;
	int			len;

	if (g_ev_fd < 0)
		return ;
	now = ev_now();
	if (g_ev_t_inject >= 0 && now - g_ev_t_inject < 40)
		return ;
	g_ev_t_inject = now;
	len = snprintf(line, sizeof(line), "inject\t%s\tmalloc\t%d\t0\n", g_ev_unit, k);
	if (write(g_ev_fd, line, (size_t)len) < 0)
		g_ev_fd = -1;
}

static int	leak_check(void); /* definie plus bas, avec les wrappers de malloc */

static int	test_end(void)
{
	int	leak;

	if (g_ev_fd >= 0 && g_ev_pending)
	{
		ev_write(g_ev_line, g_ev_len);
		g_ev_pending = 0;
	}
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

/* une verification de plus : compteur, evenements, couverture ; le contexte `info` est consomme */
static void	check_end(int ok, const char *file, int line, const char *expr)
{
	g_checks++;
	if (g_ev_fd >= 0)
		ev_check(ok, file, line, expr);
# ifdef B42_COV_BUILD
	if (g_cov && !ok)
	{
		__gcov_dump();
		_exit(0);
	}
	if (g_cov)
		__gcov_reset();
# endif
	g_info[0] = '\0';
}

static void	check_bool_gw(int ok, const char *expr, const char *file, int line,
		const char *got, const char *want)
{
	if (g_ev_fd >= 0)
	{
		ev_set_str(0, got);
		ev_set_str(1, want);
	}
	if (!ok)
		start_ko(file, line, expr);
	check_end(ok, file, line, expr);
}

static void	check_bool(int ok, const char *expr, const char *file, int line)
{
	check_bool_gw(ok, expr, file, line, ok ? "vrai" : "faux", "vrai");
}

static void	check_int(long long got, long long want, const char *expr,
		const char *file, int line)
{
	if (g_ev_fd >= 0)
	{
		ev_set_ll(0, got);
		ev_set_ll(1, want);
	}
	if (got != want && start_ko(file, line, expr))
		fprintf(stderr, "       obtenu   : %lld\n       attendu  : %lld\n",
			got, want);
	check_end(got == want, file, line, expr);
}

static void	check_sign(long long got, long long want, const char *expr,
		const char *file, int line)
{
	int	ok;

	ok = ((got > 0) - (got < 0)) == ((want > 0) - (want < 0));
	if (g_ev_fd >= 0)
	{
		ev_set_ll(0, got);
		ev_set_str(1, want > 0 ? "> 0" : want < 0 ? "< 0" : "0");
	}
	if (!ok && start_ko(file, line, expr))
		fprintf(stderr, "       obtenu   : %lld\n"
			"       attendu  : %lld (seul le signe compte)\n", got, want);
	check_end(ok, file, line, expr);
}

static void	check_ptr(const void *got, const void *want, const char *expr,
		const char *file, int line)
{
	if (g_ev_fd >= 0)
	{
		ev_set_ptr(0, got);
		ev_set_ptr(1, want);
	}
	if (got != want && start_ko(file, line, expr))
	{
		fprintf(stderr, "       obtenu   : %p\n       attendu  : %p\n",
			got, want);
		if (got != NULL && want != NULL)
			fprintf(stderr, "       (obtenu = attendu %+td octets)\n",
				(const char *)got - (const char *)want);
	}
	check_end(got == want, file, line, expr);
}

static void	check_str(const char *got, const char *want, const char *expr,
		const char *file, int line)
{
	int	same;

	same = (got == NULL && want == NULL)
		|| (got != NULL && want != NULL && strcmp(got, want) == 0);
	if (g_ev_fd >= 0)
	{
		ev_set_str(0, got);
		ev_set_str(1, want);
	}
	if (!same && start_ko(file, line, expr))
	{
		fprintf(stderr, "       obtenu   : ");
		print_str(got);
		fprintf(stderr, "\n       attendu  : ");
		print_str(want);
		fprintf(stderr, "\n");
	}
	check_end(same, file, line, expr);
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
	int		ok;

	ok = !(got == NULL || memcmp(got, want, n) != 0);
	if (g_ev_fd >= 0)
	{
		ev_set_mem(0, got, n);
		ev_set_mem(1, want, n);
	}
	if (!ok)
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
	check_end(ok, file, line, expr);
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
	va_list		ap3;
	const char	*want;
	size_t		i;
	int			ok;

	ok = (got != NULL);
	i = 0;
	va_start(ap, line);
	va_copy(ap2, ap);
	va_copy(ap3, ap);
	if (g_ev_fd >= 0)
	{
		ev_set_words(0, got);
		ev_set_words_va(1, ap3);
	}
	va_end(ap3);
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
	check_end(ok, file, line, expr);
	free_split(got);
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
	int			ok;

	size = lseek(fd, 0, SEEK_END);
	lseek(fd, 0, SEEK_SET);
	if (size < 0 || (size_t)size > sizeof(buf))
		size = 0;
	if (read(fd, buf, (size_t)size) != size)
		size = 0;
	ok = !((size_t)size != n || memcmp(buf, want, n) != 0);
	if (g_ev_fd >= 0)
	{
		ev_set_mem(0, buf, (size_t)size);
		ev_set_mem(1, want, n);
	}
	if (!ok)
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
	check_end(ok, file, line, expr);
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
