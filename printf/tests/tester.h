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
# include <fcntl.h>
# include <time.h>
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

/*
** Reference = le printf de la glibc (celui des PC de 42), meme sur macOS ou printf("%p", NULL) donne "0x0" au lieu de "(nil)".
** Seules les conversions du sujet (cspdiuxX%) sont connues ; le reste n'est pas utilise par les tests.
*/
static int	ref_vsnprintf(char *out, size_t size, const char *fmt, va_list ap);
__attribute__((unused))
static int	ref_snprintf(char *out, size_t size, const char *fmt, ...)
{
	va_list	ap;
	int		n;

	va_start(ap, fmt);
	n = ref_vsnprintf(out, size, fmt, ap);
	va_end(ap);
	return (n);
}

# define CHECK_PRINTF(...) \
	do \
	{ \
		static char	want_[OUT_MAX]; \
		int			wret_; \
		int			gret_; \
		wret_ = ref_snprintf(want_, sizeof(want_), __VA_ARGS__); \
		capture_start(); \
		ev_cur(__FILE__, __LINE__, "ft_printf(" #__VA_ARGS__ ")"); \
		gret_ = ft_printf(__VA_ARGS__); \
		capture_stop(); \
		check_printf(gret_, want_, wret_, #__VA_ARGS__, __FILE__, __LINE__); \
	} while (0)

# define CHECK_OUTPUT(call, want) \
	do \
	{ \
		ev_cur(__FILE__, __LINE__, #call); \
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
		ev_cur(__FILE__, __LINE__, #call); \
		capture_start(); \
		call; \
		capture_stop(); \
		check_bool(1, #call, __FILE__, __LINE__); \
	} while (0)

/* ------------------------------------------------------------------------- */
/*  Etat global : compteurs et contexte                                      */
/* ------------------------------------------------------------------------- */

static int	g_checks;
static int	g_fails;
static int	g_max_shown = 3;
static char	g_info[256];
/* build de couverture (run_tests.sh, B42_EVENTS defini) : libgcov ; les compteurs sont remis a zero avant chaque appel */
/* teste (ev_cur) et on s'arrete a la 1re verification KO apres les avoir ecrits : ils ne comptent que l'appel fautif */
# ifdef B42_COV_BUILD
void		__gcov_reset(void);
void		__gcov_dump(void);
static int	g_cov;
static void	cov_begin(void)
{
	if (g_cov)
		__gcov_reset();
}
static void	cov_stop(int bad)
{
	if (g_cov && bad)
	{
		__gcov_dump();
		_exit(0);
	}
}
# else
#  define cov_begin() (void)0
#  define cov_stop(bad) (void)(bad)
# endif

/* nombre d'erreurs detaillees par test : 3 par defaut, B42_MAX_SHOWN=n pour changer (run_tests.sh -v : 8) */
__attribute__((constructor))
static void	tester_init(void)
{
	const char	*v = getenv("B42_MAX_SHOWN");

	if (v != NULL && atoi(v) > 0)
		g_max_shown = atoi(v);
# ifdef B42_COV_BUILD
	v = getenv("B42_COV");
	g_cov = (v != NULL && *v);
# endif
}

/* ------------------------------------------------------------------------- */
/*  Evenements pour b42ui (ui/PROTOCOL.md). Actifs seulement si B42_EVENTS    */
/*  (fichier) et B42_UNIT (nom de l'unite) sont definis, sinon rien n'est ecrit.*/
/*  Pas de malloc ni de stdio ici : ca sert aussi dans le malloc de test.     */
/* ------------------------------------------------------------------------- */

static int			g_ev_fd = -2; /* -2 : pas encore ouvert, -1 : desactive */
static int			g_cur_fd = -1;
static char			g_ev_unit[64];
static long long	g_ev_last;
static char			g_ev_pend[1001];
static size_t		g_ev_pend_len;
static int			g_ev_ko;

static void	ev_open(void)
{
	const char	*path = getenv("B42_EVENTS");
	const char	*unit = getenv("B42_UNIT");
	const char	*cur = getenv("B42_CUR");
	size_t		i;

	g_ev_fd = -1;
	if (path == NULL || path[0] == '\0' || unit == NULL || unit[0] == '\0')
		return ;
	i = 0;
	while (unit[i] && i < sizeof(g_ev_unit) - 1)
	{
		g_ev_unit[i] = unit[i];
		i++;
	}
	g_ev_fd = open(path, O_WRONLY | O_APPEND | O_CREAT, 0644);
	if (cur != NULL && cur[0] != '\0')
		g_cur_fd = open(cur, O_WRONLY | O_CREAT, 0644);
}

static size_t	ev_cat(char *b, size_t n, size_t cap, const char *s)
{
	while (*s && n + 1 < cap)
		b[n++] = *s++;
	return (n);
}

static size_t	ev_num(char *b, size_t n, size_t cap, long long v)
{
	char				t[24];
	int					i;
	unsigned long long	u;

	u = (unsigned long long)v;
	if (v < 0)
	{
		n = ev_cat(b, n, cap, "-");
		u = 0ULL - u;
	}
	i = 0;
	while (1)
	{
		t[i++] = (char)('0' + u % 10);
		u /= 10;
		if (u == 0)
			break ;
	}
	while (i > 0)
	{
		i--;
		if (n + 1 < cap)
			b[n++] = t[i];
	}
	return (n);
}

/* ajoute une tabulation puis s[start..len) echappe a la C, au plus lim octets ("..." devant si start > 0) */
static size_t	ev_field(char *b, size_t n, size_t cap, const char *s,
		size_t len, size_t start, size_t lim)
{
	size_t			used;
	size_t			tl;
	char			tok[5];
	unsigned char	c;

	n = ev_cat(b, n, cap, "\t");
	used = 0;
	if (start > 0)
	{
		n = ev_cat(b, n, cap, "...");
		used = 3;
	}
	while (start < len)
	{
		c = (unsigned char)s[start];
		tok[0] = (char)c;
		tok[1] = '\0';
		if (c == '\n' || c == '\t' || c == '\r' || c == '\\' || c == '"')
		{
			tok[0] = '\\';
			tok[1] = (c == '\n') ? 'n' : (c == '\t') ? 't' : (c == '\r') ? 'r' : (char)c;
			tok[2] = '\0';
		}
		else if (c < 32 || c >= 127)
		{
			tok[0] = '\\';
			tok[1] = 'x';
			tok[2] = "0123456789abcdef"[c >> 4];
			tok[3] = "0123456789abcdef"[c & 15];
			tok[4] = '\0';
		}
		tl = strlen(tok);
		if (used + tl > lim || n + tl + 2 > cap)
			break ;
		n = ev_cat(b, n, cap, tok);
		used += tl;
		start++;
	}
	return (n);
}

static size_t	ev_str(char *b, size_t n, size_t cap, const char *s, size_t lim)
{
	return (ev_field(b, n, cap, s, strlen(s), 0, lim));
}

static void	ev_write(const char *b, size_t n)
{
	if (g_ev_fd >= 0 && n > 0)
		(void)!write(g_ev_fd, b, n);
}

static long long	ev_now(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ((long long)ts.tv_sec * 1000000000LL + ts.tv_nsec);
}

/* ou commencent a differer deux sorties : pour ne pas couper la difference quand c'est long */
static size_t	ev_diff_start(const char *a, size_t alen, const char *b, size_t blen)
{
	size_t	d;

	d = 0;
	while (d < alen && d < blen && a[d] == b[d])
		d++;
	if (d == alen && d == blen)
		return (0);
	return (d > 100 ? d - 40 : 0);
}

/* ce que le test est en train d'appeler (lu par run_tests.sh si ft_printf plante ou boucle) */
static void	ev_cur(const char *file, int line, const char *expr)
{
	char	b[520];
	size_t	n;

	cov_begin();
	if (g_ev_fd == -2)
		ev_open();
	if (g_cur_fd < 0)
		return ;
	n = ev_str(b, 0, sizeof(b), file, 100);
	n = ev_cat(b, n, sizeof(b), "\t");
	n = ev_num(b, n, sizeof(b), line);
	n = ev_str(b, n, sizeof(b), expr, 160);
	n = ev_cat(b, n, sizeof(b), "\n");
	(void)!pwrite(g_cur_fd, b, n, 0);
}

static void	ev_inject(const char *kind, int k)
{
	char	b[200];
	size_t	n;

	if (g_ev_fd == -2)
		ev_open();
	if (g_ev_fd < 0)
		return ;
	n = ev_cat(b, 0, sizeof(b), "inject");
	n = ev_str(b, n, sizeof(b), g_ev_unit, 40);
	n = ev_str(b, n, sizeof(b), kind, 20);
	n = ev_cat(b, n, sizeof(b), "\t");
	n = ev_num(b, n, sizeof(b), k);
	n = ev_cat(b, n, sizeof(b), "\t0\n");
	ev_write(b, n);
}

/* une verification : au plus une ligne par 40 ms (la derniere est ecrite par ev_flush) ; force = verification KO */
static void	ev_check(int num, const char *file, int line, const char *expr,
		const char *got, size_t glen, const char *want, size_t wlen,
		const char *vars, int force)
{
	size_t		n;
	size_t		st;
	long long	now;

	if (g_ev_fd == -2)
		ev_open();
	if (g_ev_fd < 0)
		return ;
	st = ev_diff_start(got, glen, want, wlen);
	n = ev_cat(g_ev_pend, 0, sizeof(g_ev_pend), "check");
	n = ev_str(g_ev_pend, n, sizeof(g_ev_pend), g_ev_unit, 40);
	n = ev_cat(g_ev_pend, n, sizeof(g_ev_pend), "\t");
	n = ev_num(g_ev_pend, n, sizeof(g_ev_pend), num);
	n = ev_cat(g_ev_pend, n, sizeof(g_ev_pend), "\t0");
	n = ev_str(g_ev_pend, n, sizeof(g_ev_pend), file, 100);
	n = ev_cat(g_ev_pend, n, sizeof(g_ev_pend), "\t");
	n = ev_num(g_ev_pend, n, sizeof(g_ev_pend), line);
	n = ev_str(g_ev_pend, n, sizeof(g_ev_pend), expr, 160);
	n = ev_field(g_ev_pend, n, sizeof(g_ev_pend), got, glen, st, 160);
	n = ev_field(g_ev_pend, n, sizeof(g_ev_pend), want, wlen, st, 160);
	n = ev_str(g_ev_pend, n, sizeof(g_ev_pend), vars, 160);
	n = ev_cat(g_ev_pend, n, sizeof(g_ev_pend), "\n");
	g_ev_pend_len = n;
	now = ev_now();
	if (force || g_ev_last == 0 || now - g_ev_last >= 40000000LL)
	{
		ev_write(g_ev_pend, g_ev_pend_len);
		g_ev_pend_len = 0;
		g_ev_last = now;
	}
}

/* ecrit la derniere verification si elle a ete retenue par la limite de debit */
static void	ev_flush(void)
{
	ev_write(g_ev_pend, g_ev_pend_len);
	g_ev_pend_len = 0;
}

/* la premiere verification KO : le resultat "value" de l'unite */
static void	ev_ko_value(const char *file, int line, const char *expr,
		const char *got, size_t glen, const char *want, size_t wlen,
		const char *msg)
{
	char	b[1001];
	size_t	n;
	size_t	st;

	if (g_ev_fd < 0 || g_ev_ko)
		return ;
	g_ev_ko = 1;
	st = ev_diff_start(got, glen, want, wlen);
	n = ev_cat(b, 0, sizeof(b), "ko");
	n = ev_str(b, n, sizeof(b), g_ev_unit, 40);
	n = ev_str(b, n, sizeof(b), file, 100);
	n = ev_cat(b, n, sizeof(b), "\t");
	n = ev_num(b, n, sizeof(b), line);
	n = ev_str(b, n, sizeof(b), expr, 160);
	n = ev_field(b, n, sizeof(b), got, glen, st, 160);
	n = ev_field(b, n, sizeof(b), want, wlen, st, 160);
	n = ev_cat(b, n, sizeof(b), "\tvalue\t-\t0\t0");
	n = ev_str(b, n, sizeof(b), msg, 160);
	n = ev_cat(b, n, sizeof(b), "\n");
	ev_write(b, n);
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

	if (g_fails > g_max_shown)
		fprintf(stderr, "  ... et %d autres verifications KO (non detaillees)\n",
			g_fails - g_max_shown);
	leak = (g_fails == 0 && leak_check());
	ev_flush();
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
	if (g_fails > g_max_shown)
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
	char	vars[300];
	char	msg[160];

	snprintf(call, sizeof(call), "ft_printf(%s)", expr);
	expr = call;
	g_checks++;
	wlen = wret < 0 ? 0 : (size_t)wret;
	same_out = ((size_t)g_got_len == wlen && memcmp(g_got, want, wlen) == 0);
	cov_stop(!same_out || gret != wret);
	if (g_ev_fd != -1)
	{
		snprintf(vars, sizeof(vars), "%s%sretour = %d, attendu %d", g_info,
			g_info[0] ? " ; " : "", gret, wret);
		ev_check(g_checks, file, line, expr, g_got, (size_t)g_got_len, want,
			wlen, vars, !same_out || gret != wret);
		if (!same_out || gret != wret)
		{
			snprintf(msg, sizeof(msg), "%s", "-");
			if (same_out)
				snprintf(msg, sizeof(msg), "Valeur de retour fausse|l'affichage est bon mais ft_printf renvoie %d au lieu de %d", gret, wret);
			ev_ko_value(file, line, expr, g_got, (size_t)g_got_len, want, wlen, msg);
		}
	}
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
	int	bad;

	g_checks++;
	bad = ((size_t)g_got_len != n || memcmp(g_got, want, n) != 0);
	cov_stop(bad);
	if (g_ev_fd != -1)
	{
		ev_check(g_checks, file, line, expr, g_got, (size_t)g_got_len, want,
			n, g_info, bad);
		if (bad)
			ev_ko_value(file, line, expr, g_got, (size_t)g_got_len, want, n, "-");
	}
	if (bad && start_ko(file, line, expr))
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
	cov_stop(!ok);
	if (g_ev_fd != -1)
	{
		ev_check(g_checks, file, line, expr, "", 0, "", 0, g_info[0] ? g_info : "-", !ok);
		if (!ok)
			ev_ko_value(file, line, expr, "faux", 4, "vrai", 4, "-");
	}
	if (!ok)
		start_ko(file, line, expr);
	g_info[0] = '\0';
}

static void	check_int(long long got, long long want, const char *expr,
		const char *file, int line)
{
	char	g[24];
	char	w[24];

	g_checks++;
	cov_stop(got != want);
	if (g_ev_fd != -1)
	{
		snprintf(g, sizeof(g), "%lld", got);
		snprintf(w, sizeof(w), "%lld", want);
		ev_check(g_checks, file, line, expr, g, strlen(g), w, strlen(w),
			g_info[0] ? g_info : "-", got != want);
		if (got != want)
			ev_ko_value(file, line, expr, g, strlen(g), w, strlen(w), "-");
	}
	if (got != want && start_ko(file, line, expr))
		fprintf(stderr, "       obtenu   : %lld\n       attendu  : %lld\n",
			got, want);
	g_info[0] = '\0';
}

static void	ref_put(char *out, size_t size, size_t *n, const char *s,
		size_t len)
{
	size_t	i;

	i = 0;
	while (i < len)
	{
		if (*n + i < size)
			out[*n + i] = s[i];
		i++;
	}
	*n += len;
}

static int	ref_vsnprintf(char *out, size_t size, const char *fmt, va_list ap)
{
	size_t		n;
	char		tmp[64];
	const char	*str;
	void		*ptr;
	int			len;

	n = 0;
	while (*fmt)
	{
		if (*fmt != '%')
		{
			ref_put(out, size, &n, fmt++, 1);
			continue ;
		}
		fmt++;
		if (*fmt == 'c')
		{
			tmp[0] = (char)va_arg(ap, int);
			ref_put(out, size, &n, tmp, 1);
		}
		else if (*fmt == 's')
		{
			str = va_arg(ap, const char *);
			if (str == NULL)
				str = "(null)";
			ref_put(out, size, &n, str, strlen(str));
		}
		else if (*fmt == 'p')
		{
			ptr = va_arg(ap, void *);
			if (ptr == NULL)
				len = snprintf(tmp, sizeof(tmp), "(nil)");
			else
				len = snprintf(tmp, sizeof(tmp), "0x%lx",
						(unsigned long)(uintptr_t)ptr);
			ref_put(out, size, &n, tmp, (size_t)len);
		}
		else if (*fmt == 'd' || *fmt == 'i')
			ref_put(out, size, &n, tmp,
				(size_t)snprintf(tmp, sizeof(tmp), "%d", va_arg(ap, int)));
		else if (*fmt == 'u')
			ref_put(out, size, &n, tmp,
				(size_t)snprintf(tmp, sizeof(tmp), "%u", va_arg(ap, unsigned)));
		else if (*fmt == 'x')
			ref_put(out, size, &n, tmp,
				(size_t)snprintf(tmp, sizeof(tmp), "%x", va_arg(ap, unsigned)));
		else if (*fmt == 'X')
			ref_put(out, size, &n, tmp,
				(size_t)snprintf(tmp, sizeof(tmp), "%X", va_arg(ap, unsigned)));
		else if (*fmt == '%')
			ref_put(out, size, &n, "%", 1);
		else
			break ;
		fmt++;
	}
	if (size > 0)
		out[n < size ? n : size - 1] = '\0';
	return ((int)n);
}

/* ------------------------------------------------------------------------- */
/*  Faire echouer malloc (si ton ft_printf en utilise) et detecter les fuites */
/*                                                                           */
/*  Linux : le script lie avec -Wl,--wrap=malloc ; LeakSanitizer cherche les  */
/*  fuites. macOS : malloc/free sont renommes a la compilation et on compte   */
/*  nous-memes les blocs jamais liberes (leakcount.h).                        */
/* ------------------------------------------------------------------------- */

void		*__real_malloc(size_t size);

# ifdef __APPLE__
#  include "leakcount.h"
#  define TRACK(p, size) leak_track((p), (size), __builtin_return_address(0))
# else
#  define TRACK(p, size) (void)0
# endif

static int	g_malloc_fail_at;
static int	g_malloc_calls;
static int	g_malloc_failed;

void	*__wrap_malloc(size_t size)
{
	void	*p;

	if (g_malloc_fail_at > 0)
	{
		g_malloc_calls++;
		if (g_malloc_calls == g_malloc_fail_at)
		{
			g_malloc_failed = 1;
			ev_inject("malloc", g_malloc_fail_at);
			return (NULL);
		}
	}
	p = __real_malloc(size);
	TRACK(p, size);
	return (p);
}

/* le n-ieme malloc a partir de maintenant echouera (0 : arreter) */
static void	malloc_fail_at_(int n, const char *file, int line)
{
	g_malloc_fail_at = n;
	g_malloc_calls = 0;
	g_malloc_failed = 0;
	if (n > 0)
		ev_cur(file, line, "ft_printf(...) pendant que le malloc a echoue");
}
# define malloc_fail_at(n) malloc_fail_at_((n), __FILE__, __LINE__)

static int	leak_check(void)
{
# ifdef __APPLE__
	return (leak_report());
# else
	return (0);
# endif
}

/* petit generateur pseudo-aleatoire (reproductible d'un lancement a l'autre) */
static unsigned int	g_seed = 42;

static unsigned int	rnd(void)
{
	g_seed = g_seed * 1103515245u + 12345u;
	return ((g_seed >> 1) ^ (g_seed << 15));
}

#endif
