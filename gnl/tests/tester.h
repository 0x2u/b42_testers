/* ************************************************************************** */
/*  tester.h : les outils partages par tous les tests de get_next_line        */
/*                                                                            */
/*  Un test = un fichier tests/test_xxx.c avec un main() qui appelle des      */
/*  CHECK_xxx puis `return (test_end());`. Chaque test est compile une fois   */
/*  par BUFFER_SIZE (-D BUFFER_SIZE=n), la meme valeur que pour ton gnl.      */
/* ************************************************************************** */

#ifndef TESTER_H
# define TESTER_H

# include <errno.h>
# include <fcntl.h>
# include <limits.h>
# include <signal.h>
# include <stdarg.h>
# include <stdint.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <time.h>
# include <sys/stat.h>
# include <sys/wait.h>
# include <unistd.h>
# include "get_next_line.h"

# ifndef BUFFER_SIZE
#  define BUFFER_SIZE 42
# endif

/* ------------------------------------------------------------------------- */
/*  Les verifications                                                        */
/* ------------------------------------------------------------------------- */

/* CHECK(cond)                la condition doit etre vraie                    */
/* CHECK_INT(a, b)            deux entiers egaux                              */
/* CHECK_LINE(got, want, n)   la ligne renvoyee = les n octets attendus,      */
/*                            puis free(got). want = NULL : got doit etre NULL*/
/* CHECK_FILE(contenu, n)     cree un fichier avec ce contenu, le lit en      */
/*                            entier avec get_next_line et compare chaque     */
/*                            ligne, puis verifie que les appels suivants     */
/*                            renvoient NULL                                  */
/* CHECK_FD(fd, contenu, n)   pareil sur un fd deja ouvert (stdin, pipe...)  */
/* info("c = %d", c)          precise le cas, affiche si le CHECK suivant rate*/

# define CHECK(cond) \
	check_bool((cond) != 0, #cond, __FILE__, __LINE__)
# define CHECK_INT(got, want) \
	check_int((long long)(got), (long long)(want), #got, __FILE__, __LINE__)
# define CHECK_LINE(got, want, n) \
	check_line((got), (want), (size_t)(n), #got, __FILE__, __LINE__)
# define CHECK_FILE(...) \
	check_file(__VA_ARGS__, __FILE__, __LINE__)
# define CHECK_FD(...) \
	check_fd(__VA_ARGS__, __FILE__, __LINE__)

/* ------------------------------------------------------------------------- */
/*  Etat global : compteurs et contexte                                      */
/* ------------------------------------------------------------------------- */

static int	g_checks;
static int	g_fails;
static int	g_max_shown = 3;
static char	g_info[256];

/* ------------------------------------------------------------------------- */
/*  Evenements pour b42ui (voir ui/PROTOCOL.md) : seulement si B42_EVENTS et   */
/*  B42_UNIT sont definis. Un write() par ligne, sans malloc (les wrappers).   */
/* ------------------------------------------------------------------------- */

static const char	*g_ev_path;
static const char	*g_ev_unit;
static const char	*g_ev_kofile;
static char			g_ev_pending[1024];
static size_t		g_ev_len;
static long long	g_ev_last;
static int			g_ev_ko_done;

static void	ev_write(const char *path, const char *buf, size_t len, int flags)
{
	int	fd;

	fd = open(path, O_WRONLY | O_CREAT | flags, 0644);
	if (fd < 0)
		return ;
	if (write(fd, buf, len) < 0)
		len = 0;
	close(fd);
}

/* copie s[0..n[ dans out (161 octets au plus) ; esc : echappement a la C, sinon les caracteres de controle deviennent des espaces */
static void	ev_str(char *out, const char *s, size_t n, int esc)
{
	size_t			o;
	size_t			i;
	char			tok[8];
	size_t			tl;
	unsigned char	c;

	o = 0;
	i = 0;
	while (s != NULL && i < n && s[i])
	{
		c = (unsigned char)s[i++];
		if (!esc)
			tok[0] = (c < 32 || c == 127) ? ' ' : (char)c;
		tl = 1;
		if (esc && c == '\n')
			tl = (size_t)snprintf(tok, sizeof(tok), "\\n");
		else if (esc && c == '\t')
			tl = (size_t)snprintf(tok, sizeof(tok), "\\t");
		else if (esc && (c == '\\' || c == '"'))
			tl = (size_t)snprintf(tok, sizeof(tok), "\\%c", c);
		else if (esc && (c < 32 || c >= 127))
			tl = (size_t)snprintf(tok, sizeof(tok), "\\x%02x", c);
		else if (esc)
			tok[0] = (char)c;
		if (o + tl > 160)
			break ;
		memcpy(out + o, tok, tl);
		o += tl;
	}
	out[o] = '\0';
}

static long long	ev_now_ms(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ((long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

static void	ev_flush(void)
{
	if (g_ev_path != NULL && g_ev_len > 0)
		ev_write(g_ev_path, g_ev_pending, g_ev_len, O_APPEND);
	g_ev_len = 0;
}

/* got / want : deja echappes ; au plus un evenement par 40 ms, le premier toujours, le dernier a test_end */
static void	ev_check(const char *expr, const char *file, int line,
		const char *got, const char *want)
{
	char		e[161];
	char		f[161];
	char		v[161];
	long long	now;

	if (g_ev_path == NULL || g_ev_unit == NULL)
		return ;
	ev_str(e, expr, 160, 1);
	ev_str(f, file, 160, 1);
	ev_str(v, g_info, sizeof(g_info), 0);
	g_ev_len = (size_t)snprintf(g_ev_pending, sizeof(g_ev_pending),
			"check\t%s\t%d\t0\t%s\t%d\t%s\t%s\t%s\t%s\n", g_ev_unit,
			g_checks, f, line, e, got, want, v[0] ? v : "-");
	now = ev_now_ms();
	if (g_checks == 1 || now - g_ev_last >= 40)
	{
		ev_flush();
		g_ev_last = now;
	}
}

/* la premiere verification ratee : run_tests.sh en fait l'evenement ko (kind value) */
static void	ev_ko(const char *expr, const char *file, int line,
		const char *got, const char *want)
{
	char	e[161];
	char	f[161];
	char	buf[1024];
	int		len;

	if (g_ev_kofile == NULL || g_ev_unit == NULL || g_ev_ko_done)
		return ;
	g_ev_ko_done = 1;
	ev_str(e, expr, 160, 1);
	ev_str(f, file, 160, 1);
	len = snprintf(buf, sizeof(buf), "ko\t%s\t%s\t%d\t%s\t%s\t%s\tvalue\t-\t0\t0\t-\n",
			g_ev_unit, f, line, e, got, want);
	ev_write(g_ev_kofile, buf, (size_t)len, O_TRUNC);
}

static void	ev_bool(int ok, const char *expr, const char *file, int line)
{
	ev_check(expr, file, line, ok ? "true" : "false", "true");
	if (!ok)
		ev_ko(expr, file, line, "false", "true");
}

static void	ev_int(long long got, long long want, const char *expr,
		const char *file, int line)
{
	char	g[32];
	char	w[32];

	snprintf(g, sizeof(g), "%lld", got);
	snprintf(w, sizeof(w), "%lld", want);
	ev_check(expr, file, line, g, w);
	if (got != want)
		ev_ko(expr, file, line, g, w);
}

static void	ev_line(const char *got, size_t glen, const char *want, size_t n,
		int ok, const char *expr, const char *file, int line)
{
	char	g[161];
	char	w[161];

	if (g_ev_path == NULL || g_ev_unit == NULL)
		return ;
	if (got != NULL)
		ev_str(g, got, glen, 1);
	else
		snprintf(g, sizeof(g), "(null)");
	if (want != NULL)
		ev_str(w, want, n, 1);
	else
		snprintf(w, sizeof(w), "(null)");
	ev_check(expr, file, line, g, w);
	if (!ok)
		ev_ko(expr, file, line, g, w);
}

static void	ev_inject(const char *kind, int k)
{
	char	buf[256];
	int		len;

	if (g_ev_path == NULL || g_ev_unit == NULL || k <= 0)
		return ;
	len = snprintf(buf, sizeof(buf), "inject\t%s\t%s\t%d\t0\n", g_ev_unit, kind, k);
	ev_write(g_ev_path, buf, (size_t)len, O_APPEND);
}

# ifdef B42_COV_BUILD
/* build de couverture (run_tests.sh, B42_EVENTS defini) : libgcov ; compteurs remis a zero apres chaque verification reussie,
** ecrits a la 1re qui rate */
void				__gcov_reset(void);
void				__gcov_dump(void);
static int			g_cov;
# endif

static void	cov_check(int ok)
{
# ifdef B42_COV_BUILD
	if (!g_cov)
		return ;
	if (!ok)
	{
		__gcov_dump();
		_exit(0);
	}
	__gcov_reset();
# else
	(void)ok;
# endif
}

/* nombre d'erreurs detaillees par test : 3 par defaut, B42_MAX_SHOWN=n pour changer (run_tests.sh -v : 8) */
__attribute__((constructor))
static void	tester_init(void)
{
	const char	*v = getenv("B42_MAX_SHOWN");
	const char	*p = getenv("B42_EVENTS");
	const char	*u = getenv("B42_UNIT");

	if (v != NULL && atoi(v) > 0)
		g_max_shown = atoi(v);
# ifdef B42_COV_BUILD
	g_cov = (getenv("B42_COV") != NULL && getenv("B42_COV")[0]);
# endif
	if (p != NULL && p[0] && u != NULL && u[0])
	{
		g_ev_path = p;
		g_ev_unit = u;
		g_ev_kofile = getenv("B42_KOFILE");
	}
}

static int	leak_check(void); /* definie plus bas : seulement utile sur macOS */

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
	int	leak;

	ev_flush();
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
	ev_bool(ok, expr, file, line);
	cov_check(ok);
	if (!ok)
		start_ko(file, line, expr);
	g_info[0] = '\0';
}

static void	check_int(long long got, long long want, const char *expr,
		const char *file, int line)
{
	g_checks++;
	ev_int(got, want, expr, file, line);
	cov_check(got == want);
	if (got != want && start_ko(file, line, expr))
		fprintf(stderr, "       obtenu   : %lld\n       attendu  : %lld\n",
			got, want);
	g_info[0] = '\0';
}

/* renvoie 1 si la ligne est bonne ; libere toujours `got` */
static int	check_line(char *got, const char *want, size_t n,
		const char *expr, const char *file, int line)
{
	int		ok;
	size_t	glen;

	g_checks++;
	glen = got ? strlen(got) : 0;
	if (want == NULL)
		ok = (got == NULL);
	else
		ok = (got != NULL && glen == n && memcmp(got, want, n) == 0);
	ev_line(got, glen, want, n, ok, expr, file, line);
	cov_check(ok);
	if (!ok && start_ko(file, line, expr))
	{
		fprintf(stderr, "       obtenu   : ");
		print_bytes(got, glen);
		if (got)
			fprintf(stderr, "  (%zu octets)", glen);
		fprintf(stderr, "\n       attendu  : ");
		print_bytes(want, n);
		if (want)
			fprintf(stderr, "  (%zu octets)", n);
		fprintf(stderr, "\n");
	}
	free(got);
	g_info[0] = '\0';
	return (ok);
}

/* ------------------------------------------------------------------------- */
/*  Fichiers temporaires                                                     */
/* ------------------------------------------------------------------------- */

/* cree un fichier avec ce contenu et renvoie un fd en lecture seule */
static int	file_with(const void *content, size_t n)
{
	char	path[] = "/tmp/gnl_test_XXXXXX";
	int		fd;
	size_t	done;
	ssize_t	w;

	fd = mkstemp(path);
	if (fd < 0)
	{
		perror("mkstemp");
		exit(2);
	}
	done = 0;
	while (done < n)
	{
		w = write(fd, (const char *)content + done, n - done);
		if (w <= 0)
			exit(2);
		done += (size_t)w;
	}
	close(fd);
	fd = open(path, O_RDONLY);
	unlink(path);
	if (fd < 0)
		exit(2);
	return (fd);
}

/* longueur de la prochaine ligne attendue dans s[0..n[ (\n compris) */
static size_t	next_line_len(const char *s, size_t n)
{
	const char	*nl;

	nl = memchr(s, '\n', n);
	if (nl == NULL)
		return (n);
	return ((size_t)(nl - s) + 1);
}

/* lit tout `fd` avec get_next_line et compare au contenu attendu */
static void	check_fd(int fd, const char *content, size_t n,
		const char *file, int line)
{
	char	saved[256];
	char	label[300];
	size_t	pos;
	size_t	len;
	int		num;

	snprintf(saved, sizeof(saved), "%s", g_info);
	pos = 0;
	num = 1;
	while (pos < n)
	{
		len = next_line_len(content + pos, n - pos);
		snprintf(label, sizeof(label), "%s%sligne %d", saved,
			saved[0] ? ", " : "", num);
		info("%s", label);
		if (!check_line(get_next_line(fd), content + pos, len,
				"get_next_line(fd)", file, line))
			return ;
		pos += len;
		num++;
	}
	snprintf(label, sizeof(label), "%s%sapres la derniere ligne : NULL",
		saved, saved[0] ? ", " : "");
	info("%s", label);
	check_line(get_next_line(fd), NULL, 0, "get_next_line(fd)", file, line);
	info("%s (2e appel)", label);
	check_line(get_next_line(fd), NULL, 0, "get_next_line(fd)", file, line);
}

static void	check_file(const char *content, size_t n, const char *file,
		int line)
{
	int	fd;

	fd = file_with(content, n);
	check_fd(fd, content, n, file, line);
	close(fd);
}

/* vide ce qui reste sur fd (pour repartir propre), sans rien verifier */
static void	drain(int fd)
{
	char	*l;
	int		guard;

	guard = 0;
	while (guard++ < 100000)
	{
		l = get_next_line(fd);
		if (l == NULL)
			break ;
		free(l);
	}
}

/* ------------------------------------------------------------------------- */
/*  Faire echouer malloc et read                                             */
/*                                                                           */
/*  Le script lie avec -Wl,--wrap=malloc -Wl,--wrap=read : les appels de      */
/*  get_next_line passent par les __wrap_xxx ci-dessous.                      */
/* ------------------------------------------------------------------------- */

void		*__real_malloc(size_t size);
ssize_t		__real_read(int fd, void *buf, size_t n);

/* macOS : pas de --wrap ni de LeakSanitizer ; on compte nous-memes les fuites (voir leakcount.h) */
# ifdef __APPLE__
#  include "leakcount.h"
#  define TRACK(p, size) leak_track((p), (size), __builtin_return_address(0))
# else
#  define TRACK(p, size) (void)0
# endif

static int	g_malloc_fail_at;
static int	g_malloc_calls;
static int	g_malloc_failed;
static int	g_read_fail_at;
static int	g_read_calls;
static int	g_read_failed;

void	*__wrap_malloc(size_t size)
{
	if (g_malloc_fail_at > 0)
	{
		g_malloc_calls++;
		if (g_malloc_calls == g_malloc_fail_at)
		{
			g_malloc_failed = 1;
			return (NULL);
		}
	}
	{
		void	*p;

		p = __real_malloc(size);
		TRACK(p, size);
		return (p);
	}
}

ssize_t	__wrap_read(int fd, void *buf, size_t n)
{
	if (g_read_fail_at > 0)
	{
		g_read_calls++;
		if (g_read_calls == g_read_fail_at)
		{
			g_read_failed = 1;
			errno = EIO;
			return (-1);
		}
	}
	return (__real_read(fd, buf, n));
}

/* le n-ieme malloc (ou read) a partir de maintenant echouera */
static void	malloc_fail_at(int n)
{
	ev_inject("malloc", n);
	g_malloc_fail_at = n;
	g_malloc_calls = 0;
	g_malloc_failed = 0;
}

static void	read_fail_at(int n)
{
	ev_inject("read", n);
	g_read_fail_at = n;
	g_read_calls = 0;
	g_read_failed = 0;
}

/* ------------------------------------------------------------------------- */
/*  Divers                                                                   */
/* ------------------------------------------------------------------------- */

static unsigned int	g_seed = 42;

static unsigned int	rnd(void)
{
	g_seed = g_seed * 1103515245u + 12345u;
	return ((g_seed >> 1) ^ (g_seed << 15));
}

/* une ligne de n caracteres imprimables (sans \n), terminee par \0 */
static char	*make_text(size_t n)
{
	char	*s;
	size_t	i;

	s = __real_malloc(n + 1);
	if (s == NULL)
		exit(2);
	i = 0;
	while (i < n)
	{
		s[i] = (char)('a' + (i % 26));
		i++;
	}
	s[n] = '\0';
	return (s);
}

/* 1 si des blocs de malloc sont perdus (macOS) ; sur Linux c'est LeakSanitizer qui s'en charge */
static int	leak_check(void)
{
# ifdef __APPLE__
	return (leak_report());
# else
	return (0);
# endif
}

#endif
