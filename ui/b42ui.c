/* ************************************************************************** */
/*  b42ui : l'afficheur des testeurs b42                                      */
/*                                                                            */
/*  Un tableau de bord dans le terminal : la grille des fonctions (ou la      */
/*  matrice test x BUFFER_SIZE de gnl) qui change d'etat en direct, la        */
/*  progression, l'injection d'echecs, les KO, et sur le cote un panneau      */
/*  « debugger » : la fonction testee, la ligne du test en cours (le vrai     */
/*  source), ce qui est compare (diff caractere par caractere), et au KO ton  */
/*  propre code avec la ligne fautive ou les lignes executees.                */
/*                                                                            */
/*    b42ui --follow EVENTS [--rerun 'CMD']   evenements d'un testeur en direct */
/*    b42ui --replay EVENTS [--size WxH] [--select NOM] [--view 0|1]  une image */
/*    b42ui --demo --project ~/libft ../libft/tests      evenements fabriques  */
/*                                                                            */
/*  Protocole des evenements : PROTOCOL.md.                                   */
/* ************************************************************************** */

#ifdef __APPLE__
# define _DARWIN_C_SOURCE
#else
# define _POSIX_C_SOURCE 200809L
#endif
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define MAXFN 160
#define MAXGRP 8
#define MAXROWS 32
#define MAXCOLS 16
#define MAXCOV 400
#define MAXLINE 4096
#define MAXROW 120
#define SRCMAX 800
#define NSRC 192

/* --- couleurs (256) ------------------------------------------------------ */
#define RST "\033[0m"
#define BOLD "\033[1m"
#define DIM "\033[38;5;244m"
#define GRN "\033[38;5;78m"
#define RED "\033[38;5;203m"
#define YEL "\033[38;5;221m"
#define BLU "\033[38;5;111m"
#define VIO "\033[38;5;141m"
#define CYA "\033[38;5;80m"
#define REV "\033[7m"
#define BGL "\033[48;5;237m"
#define BGR "\033[48;5;52m"
#define BGG "\033[48;5;22m"

typedef enum { S_PEND, S_RUN, S_OK, S_KO, S_SKIP } State;

typedef struct
{
	char	name[48];
	char	row[40];
	char	col[24];
	int		grp;
	State	st;
	int		prov;			/* resultat provisoire (evenement fin), pas encore definitif */
	int		n;
	int		total;			/* 0 : inconnu */
	char	file[160];
	int		line;
	char	expr[240];
	char	got[200];
	char	want[200];
	char	vars[120];
	char	kind[16];		/* KO : value, sanitizer, crash, timeout, compile, file */
	char	ufile[120];		/* ton code : fichier (relatif au projet) et lignes */
	int		uline;
	int		aline;
	char	msg[200];
	char	mkind[8];		/* echec force en cours */
	int		mk;
	int		mtot;
	int		cs;				/* ta fonction (libft) : premiere et derniere ligne dans cfile */
	int		ce;
	int		ctried;
	char	cfile[300];
	char	covfile[120];
	int		ncov;
	int		covl[MAXCOV];
	int		covc[MAXCOV];
	double	t0;
	double	t1;
}	Fn;

static Fn		g_fn[MAXFN];
static int		g_nfn;
static char		g_grp[MAXGRP][40];
static int		g_ngrp;
static char		g_proj[48] = "test";
static char		g_shown[200] = "";
static char		g_san[80] = "";
static char		g_projdir[300] = "";
static char		g_testdir[300] = "";
static int		g_isl;				/* libft : ta fonction = ft_<nom>.c */
static int		g_matrix;
static char		g_cols[MAXCOLS][24];
static int		g_ncols;
static char		g_rows[MAXROWS][40];
static int		g_nrows;
static int		g_mat[MAXROWS][MAXCOLS];
static char		g_phase[160] = "";
static struct { int ok; char t[160]; }	g_pre[8];
static int		g_npre;
static char		g_trace[10][160];
static int		g_ntrace;
static int		g_done;
static int		g_demo;
static int		g_focus = -1;
static int		g_sel = -1;
static int		g_cscroll;			/* decalage de la fenetre de code (PgUp / PgDn, [ ]) */
static int		g_view = -1;		/* -1 auto (ta fonction au KO), 0 le test, 1 ta fonction */
static int		g_detail;			/* terminal etroit : le debugger a la place de la grille */
static int		g_pause;
static int		g_watch;
static int		g_gridcols = 1;
static double	g_t0;
static double	g_tend;
static double	g_virtual = -1;		/* >= 0 : horloge simulee (--replay, --demo --snapshot) */
static int		g_W = 120;
static int		g_H = 36;
static const char	*g_rerun;
static pid_t	g_child;
static char		g_ev2[200];
static volatile sig_atomic_t	g_winch = 1;
static volatile sig_atomic_t	g_quit;

/* --- temps --------------------------------------------------------------- */
static double	now(void)
{
	struct timespec	ts;

	if (g_virtual >= 0)
		return (g_virtual);
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (ts.tv_sec + ts.tv_nsec / 1e9);
}

/* --- petits outils de texte ---------------------------------------------- */
static void	ap(char *dst, const char *fmt, ...)
{
	size_t	n;
	va_list	a;

	n = strlen(dst);
	va_start(a, fmt);
	vsnprintf(dst + n, MAXLINE - n, fmt, a);
	va_end(a);
}

static int	vis(const char *s)
{
	int	n;

	n = 0;
	while (*s)
	{
		if (*s == '\033')
		{
			while (*s && *s != 'm')
				s++;
			if (*s)
				s++;
			continue ;
		}
		if (((unsigned char)*s & 0xC0) != 0x80)
			n++;
		s++;
	}
	return (n);
}

/* copie s dans dst en ne gardant que w colonnes visibles, complete avec des espaces */
static void	clipad(char *dst, const char *s, int w)
{
	int		n;
	size_t	o;

	n = 0;
	o = 0;
	while (*s && o < MAXLINE - 16)
	{
		if (*s == '\033')
		{
			while (*s && *s != 'm' && o < MAXLINE - 16)
				dst[o++] = *s++;
			if (*s)
				dst[o++] = *s++;
			continue ;
		}
		if (((unsigned char)*s & 0xC0) != 0x80)
		{
			if (n >= w)
				break ;
			n++;
		}
		dst[o++] = *s++;
		while (((unsigned char)*s & 0xC0) == 0x80 && o < MAXLINE - 16)
			dst[o++] = *s++;
	}
	dst[o] = '\0';
	ap(dst, RST);
	while (n++ < w && strlen(dst) < MAXLINE - 8)
		ap(dst, " ");
}

static void	trim(char *s)
{
	size_t	n;

	n = strlen(s);
	while (n && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\n' || s[n - 1] == '\r'))
		s[--n] = '\0';
}

static void	cpy(char *dst, size_t cap, const char *src)
{
	snprintf(dst, cap, "%.*s", (int)cap - 1, src);
}

static int	is_id(int c)
{
	return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || (c >= '0' && c <= '9'));
}

/* --- sources (cache) ------------------------------------------------------ */
typedef struct
{
	char	path[300];
	char	*ln[SRCMAX];
	int		n;
}	Src;

static Src	g_src[NSRC];
static int	g_nsrc;

static FILE	*open_try(const char *path)
{
	FILE	*f;
	char	buf[700];

	f = fopen(path, "r");
	if (!f && path[0] != '/' && g_testdir[0])
	{
		snprintf(buf, sizeof(buf), "%.300s/%.300s", g_testdir, path);
		f = fopen(buf, "r");
	}
	return (f);
}

static Src	*src_get(const char *path)
{
	int		i;
	FILE	*f;
	char	buf[512];
	Src		*s;

	i = 0;
	while (i < g_nsrc)
	{
		if (!strcmp(g_src[i].path, path))
			return (g_src[i].n ? &g_src[i] : NULL);
		i++;
	}
	if (g_nsrc >= NSRC)
		return (NULL);
	s = &g_src[g_nsrc++];
	cpy(s->path, sizeof(s->path), path);
	f = open_try(path);
	if (!f)
		return (NULL);
	while (s->n < SRCMAX && fgets(buf, sizeof(buf), f))
	{
		trim(buf);
		s->ln[s->n++] = strdup(buf);
	}
	fclose(f);
	return (s->n ? s : NULL);
}

static void	src_forget(const char *path)
{
	int	i;
	int	k;

	i = 0;
	while (i < g_nsrc)
	{
		if (!strcmp(g_src[i].path, path))
		{
			k = 0;
			while (k < g_src[i].n)
				free(g_src[i].ln[k++]);
			g_src[i].n = 0;
			g_src[i].path[0] = '\0';
		}
		i++;
	}
}

/* --- coloration syntaxique minimale du C --------------------------------- */
static void	hl(char *out, const char *src)
{
	const char	*kw[] = {"int", "char", "size_t", "void", "return", "while", "if", "else", "NULL", "unsigned", "long", "const", "static", "struct", "typedef", NULL};
	char		ex[600];
	const char	*s;
	int			i;
	int			j;
	int			k;
	int			ind;
	int			col;

	col = 0;
	k = 0;
	while (*src && k < 590)
	{
		if (*src == '\t')
		{
			j = 4 - col % 4;
			while (j-- > 0 && k < 590)
			{
				ex[k++] = ' ';
				col++;
			}
		}
		else
		{
			ex[k++] = *src;
			if (((unsigned char)*src & 0xC0) != 0x80)
				col++;
		}
		src++;
	}
	ex[k] = '\0';
	s = ex;
	out[0] = '\0';
	ind = 0;
	while (*s == ' ')
	{
		ind++;
		s++;
	}
	ind /= 2;
	while (ind-- > 0)
		ap(out, " ");
	i = 0;
	while (s[i])
	{
		if (s[i] == '/' && s[i + 1] == '*')
		{
			ap(out, DIM "%s" RST, s + i);
			return ;
		}
		if (s[i] == '"' || s[i] == '\'')
		{
			j = i + 1;
			while (s[j] && s[j] != s[i])
				j += (s[j] == '\\' && s[j + 1]) ? 2 : 1;
			if (s[j])
				j++;
			ap(out, GRN "%.*s" RST, j - i, s + i);
			i = j;
		}
		else if (s[i] >= '0' && s[i] <= '9')
		{
			j = i;
			while (is_id(s[j]) || s[j] == '.')
				j++;
			ap(out, YEL "%.*s" RST, j - i, s + i);
			i = j;
		}
		else if (is_id(s[i]))
		{
			j = i;
			while (is_id(s[j]))
				j++;
			if (!strncmp(s + i, "CHECK", 5) || !strncmp(s + i, "NO_CRASH", 8) || !strncmp(s + i, "info", 4))
				ap(out, BLU BOLD "%.*s" RST, j - i, s + i);
			else
			{
				k = 0;
				while (kw[k] && (strlen(kw[k]) != (size_t)(j - i) || strncmp(kw[k], s + i, j - i)))
					k++;
				if (kw[k])
					ap(out, VIO "%.*s" RST, j - i, s + i);
				else if (s[j] == '(')
					ap(out, CYA "%.*s" RST, j - i, s + i);
				else
					ap(out, "%.*s", j - i, s + i);
			}
			i = j;
		}
		else
			ap(out, "%c", s[i++]);
	}
}

/* --- evenements ------------------------------------------------------------ */
static int	fn_find(const char *name)
{
	int	i;

	i = 0;
	while (i < g_nfn)
	{
		if (!strcmp(g_fn[i].name, name))
			return (i);
		i++;
	}
	return (-1);
}

static void	pick_focus(void)
{
	int	i;

	if (g_focus >= 0 && g_fn[g_focus].st == S_RUN)
		return ;
	i = 0;
	while (i < g_nfn && g_fn[i].st != S_RUN)
		i++;
	if (i < g_nfn)
		g_focus = i;
}

static int	mat_row(const char *r)
{
	int	i;

	i = 0;
	while (i < g_nrows)
	{
		if (!strcmp(g_rows[i], r))
			return (i);
		i++;
	}
	if (g_nrows >= MAXROWS)
		return (-1);
	cpy(g_rows[g_nrows], 40, r);
	return (g_nrows++);
}

static int	mat_col(const char *c)
{
	int	i;

	i = 0;
	while (i < g_ncols)
	{
		if (!strcmp(g_cols[i], c))
			return (i);
		i++;
	}
	if (g_ncols >= MAXCOLS)
		return (-1);
	cpy(g_cols[g_ncols], 24, c);
	return (g_ncols++);
}

/* expression ecrite echappee a la C dans l'evenement : on la montre telle qu'elle est dans le source (\" -> ", \\ -> \) */
static void	unq(char *dst, size_t cap, const char *s)
{
	size_t	o;

	o = 0;
	while (*s && o + 1 < cap)
	{
		if (*s == '\\' && (s[1] == '"' || s[1] == '\\'))
			s++;
		dst[o++] = *s++;
	}
	dst[o] = '\0';
}

/* chaines obtenu / attendu : seuls les guillemets echappes redeviennent des guillemets (\n reste visible) */
static void	unq_quotes(char *dst, size_t cap, const char *s)
{
	size_t	o;

	o = 0;
	while (*s && o + 1 < cap)
	{
		if (*s == '\\' && s[1] == '"')
			s++;
		dst[o++] = *s++;
	}
	dst[o] = '\0';
}

/* nom ligne@colonne -> case de la matrice */
static void	mat_place(int idx)
{
	Fn		*fn;
	char	*at;
	size_t	rl;
	int		r;
	int		c;

	fn = &g_fn[idx];
	at = strchr(fn->name, '@');
	if (!at)
		return ;
	rl = (size_t)(at - fn->name);
	if (rl >= sizeof(fn->row))
		rl = sizeof(fn->row) - 1;
	memcpy(fn->row, fn->name, rl);
	fn->row[rl] = '\0';
	cpy(fn->col, sizeof(fn->col), at + 1);
	r = mat_row(fn->row);
	c = mat_col(fn->col);
	if (r >= 0 && c >= 0)
		g_mat[r][c] = idx;
}

static void	reset_unit(Fn *fn)
{
	fn->n = 0;
	fn->total = 0;
	fn->kind[0] = fn->ufile[0] = fn->msg[0] = fn->covfile[0] = '\0';
	fn->got[0] = fn->want[0] = fn->expr[0] = fn->vars[0] = '\0';
	fn->uline = fn->aline = fn->ncov = fn->mk = 0;
	fn->prov = 0;
	fn->cs = fn->ce = fn->ctried = 0;
}

static void	set_ko_from_code(Fn *fn, int code)
{
	fn->st = S_KO;
	if (!fn->kind[0])
		cpy(fn->kind, sizeof(fn->kind), code == 1 ? "value" : code == 42 ? "sanitizer" : code == 124 ? "timeout" : "crash");
}

/* src : 0 evenements du testeur, 1 d'une relance (on ignore la declaration de la grille) */
static void	handle_line(char *line, int src)
{
	char	*f[16];
	int		n;
	char	*p;
	int		i;
	Fn		*fn;

	trim(line);
	if (!line[0])
		return ;
	n = 0;
	p = line;
	while (n < 16)
	{
		f[n++] = p;
		p = strchr(p, '\t');
		if (!p)
			break ;
		*p++ = '\0';
	}
	if (!strcmp(f[0], "hello"))
	{
		if (src || n < 6)
			return ;
		cpy(g_proj, sizeof(g_proj), f[1]);
		cpy(g_shown, sizeof(g_shown), f[2]);
		cpy(g_san, sizeof(g_san), f[3]);
		cpy(g_projdir, sizeof(g_projdir), f[4]);
		cpy(g_testdir, sizeof(g_testdir), f[5]);
		g_isl = !strcmp(g_proj, "libft");
	}
	else if (!strcmp(f[0], "group"))
	{
		if (!src && n >= 2 && g_ngrp < MAXGRP)
			cpy(g_grp[g_ngrp++], 40, f[1]);
	}
	else if (!strcmp(f[0], "layout"))
	{
		if (src || n < 2)
			return ;
		g_matrix = !strcmp(f[1], "matrix");
		i = 2;
		while (g_matrix && i < n)
			mat_col(f[i++]);
		i = 0;
		while (g_matrix && i < g_nfn)
			mat_place(i++);
	}
	else if (!strcmp(f[0], "fn"))
	{
		if (src || n < 2 || g_nfn >= MAXFN || fn_find(f[1]) >= 0)
			return ;
		fn = &g_fn[g_nfn++];
		memset(fn, 0, sizeof(*fn));
		cpy(fn->name, sizeof(fn->name), f[1]);
		fn->grp = g_ngrp ? g_ngrp - 1 : 0;
		fn->st = S_PEND;
		fn->t0 = fn->t1 = 0;
		if (g_matrix)
			mat_place(g_nfn - 1);
	}
	else if (!strcmp(f[0], "phase"))
	{
		if (n >= 2)
			cpy(g_phase, sizeof(g_phase), f[1]);
	}
	else if (!strcmp(f[0], "pre"))
	{
		if (!src && n >= 3 && g_npre < 8)
		{
			g_pre[g_npre].ok = !strcmp(f[1], "ok");
			cpy(g_pre[g_npre].t, 160, f[2]);
			g_npre++;
		}
	}
	else if (!strcmp(f[0], "done"))
	{
		if (!src)
		{
			g_done = 1;
			g_tend = now();
			g_phase[0] = '\0';
		}
	}
	else if (n >= 2 && (i = fn_find(f[1])) >= 0)
	{
		fn = &g_fn[i];
		if (!strcmp(f[0], "start"))
		{
			reset_unit(fn);
			fn->st = S_RUN;
			fn->t0 = now();
			fn->t1 = 0;
			pick_focus();
		}
		else if (!strcmp(f[0], "check") && n >= 9)
		{
			if (fn->st == S_PEND || fn->st == S_OK || fn->st == S_SKIP)
			{
				fn->st = S_RUN;
				if (!fn->t0)
					fn->t0 = now();
			}
			fn->n = atoi(f[2]);
			fn->total = atoi(f[3]);
			if (fn->st != S_KO)
			{
				/* apres un KO le test continue : on garde la verification fautive */
				cpy(fn->file, sizeof(fn->file), f[4]);
				fn->line = atoi(f[5]);
				unq(fn->expr, sizeof(fn->expr), f[6]);
				unq_quotes(fn->got, sizeof(fn->got), f[7]);
				unq_quotes(fn->want, sizeof(fn->want), f[8]);
				cpy(fn->vars, sizeof(fn->vars), n > 9 ? f[9] : "");
				fn->mk = 0;
			}
			{
				const char	*b = strrchr(fn->file, '/');

				{
					char	ex[240];

					unq(ex, sizeof(ex), f[6]);
					snprintf(g_trace[g_ntrace++ % 10], 160, "%.40s:%s  %.100s", b ? b + 1 : f[4], f[5], ex);
				}
			}
			pick_focus();
		}
		else if (!strcmp(f[0], "inject") && n >= 5)
		{
			cpy(fn->mkind, sizeof(fn->mkind), f[2]);
			fn->mk = atoi(f[3]);
			fn->mtot = atoi(f[4]);
		}
		else if (!strcmp(f[0], "fin") && n >= 4)
		{
			int	code = atoi(f[2]);

			fn->mk = 0;
			fn->t1 = now();
			fn->n = atoi(f[3]) ? atoi(f[3]) : fn->n;
			if (fn->st == S_RUN || fn->st == S_PEND)
			{
				fn->prov = 1;
				if (code == 0)
					fn->st = S_OK;
				else
					set_ko_from_code(fn, code);
			}
		}
		else if (!strcmp(f[0], "ok"))
		{
			fn->st = S_OK;
			fn->prov = 0;
			fn->mk = 0;
			if (n >= 3 && atoi(f[2]))
				fn->n = atoi(f[2]);
			if (!fn->t1)
				fn->t1 = now();
		}
		else if (!strcmp(f[0], "skip"))
		{
			fn->st = S_SKIP;
			fn->prov = 0;
			cpy(fn->msg, sizeof(fn->msg), n >= 3 ? f[2] : "");
		}
		else if (!strcmp(f[0], "ko") && n >= 12)
		{
			fn->st = S_KO;
			fn->prov = 0;
			fn->mk = 0;
			if (!fn->t1)
				fn->t1 = now();
			if (strcmp(f[2], "-"))
				cpy(fn->file, sizeof(fn->file), f[2]);
			if (atoi(f[3]))
				fn->line = atoi(f[3]);
			unq(fn->expr, sizeof(fn->expr), f[4]);
			unq_quotes(fn->got, sizeof(fn->got), f[5]);
			unq_quotes(fn->want, sizeof(fn->want), f[6]);
			cpy(fn->kind, sizeof(fn->kind), f[7]);
			cpy(fn->ufile, sizeof(fn->ufile), strcmp(f[8], "-") ? f[8] : "");
			fn->uline = atoi(f[9]);
			fn->aline = atoi(f[10]);
			cpy(fn->msg, sizeof(fn->msg), strcmp(f[11], "-") ? f[11] : "");
		}
		else if (!strcmp(f[0], "cov") && n >= 4)
		{
			char	*q;

			cpy(fn->covfile, sizeof(fn->covfile), f[2]);
			fn->ncov = 0;
			q = f[3];
			while (*q && fn->ncov < MAXCOV)
			{
				fn->covl[fn->ncov] = atoi(q);
				q = strchr(q, '=');
				if (!q)
					break ;
				fn->covc[fn->ncov++] = atoi(++q);
				q = strchr(q, ',');
				if (!q)
					break ;
				q++;
			}
		}
		if (fn->st != S_RUN)
			pick_focus();
	}
}

/* --- lecture en direct d'un fichier d'evenements ------------------------------ */
typedef struct
{
	char	path[300];
	long	off;
	char	buf[MAXLINE * 2];
	size_t	len;
	int		src;
}	Tail;

static Tail	g_tail[2];

static void	state_reset(void)
{
	memset(g_fn, 0, sizeof(g_fn));
	g_nfn = g_ngrp = g_ncols = g_nrows = g_npre = g_ntrace = 0;
	g_done = 0;
	g_matrix = 0;
	g_focus = g_sel = -1;
	g_phase[0] = '\0';
	memset(g_mat, -1, sizeof(g_mat));
	g_t0 = now();
}

static int	tail_poll(Tail *t)
{
	FILE		*f;
	struct stat	st;
	size_t		n;
	char		*nl;
	int			got;

	if (!t->path[0] || stat(t->path, &st) != 0)
		return (0);
	if (st.st_size < t->off)
	{
		t->off = 0;
		t->len = 0;
		if (!t->src)
			state_reset();
	}
	if (st.st_size == t->off)
		return (0);
	f = fopen(t->path, "r");
	if (!f)
		return (0);
	fseek(f, t->off, SEEK_SET);
	got = 0;
	while ((n = fread(t->buf + t->len, 1, sizeof(t->buf) - t->len - 1, f)) > 0)
	{
		t->len += n;
		t->off += (long)n;
		t->buf[t->len] = '\0';
		while ((nl = strchr(t->buf, '\n')))
		{
			*nl = '\0';
			handle_line(t->buf, t->src);
			got = 1;
			t->len -= (size_t)(nl + 1 - t->buf);
			memmove(t->buf, nl + 1, t->len + 1);
		}
		if (t->len >= sizeof(t->buf) - 2)
			t->len = 0;
	}
	fclose(f);
	return (got);
}

/* --- relance d'une unite (touche r, mode watch) --------------------------------- */
static int	g_seq;

static void	rerun(const char *unit)
{
	char	cmd[700];
	char	u[100];
	int		i;
	pid_t	pid;

	if (!g_rerun || g_child > 0 || g_demo)
		return ;
	i = 0;
	u[0] = '\0';
	while (unit && unit[i] && i < 90)
	{
		if (!(is_id(unit[i]) || unit[i] == '@' || unit[i] == '%'))
			return ;
		u[i] = unit[i];
		i++;
	}
	u[i] = '\0';
	snprintf(g_ev2, sizeof(g_ev2), "/tmp/b42ui-%d-%d.ev", (int)getpid(), g_seq++);
	snprintf(cmd, sizeof(cmd), "%.500s %s", g_rerun, u);
	pid = fork();
	if (pid == 0)
	{
		int	nul;

		setsid();
		nul = open("/dev/null", O_RDWR);
		if (nul >= 0)
		{
			dup2(nul, 0);
			dup2(nul, 1);
			dup2(nul, 2);
		}
		setenv("B42_EVENTS", g_ev2, 1);
		execl("/bin/sh", "sh", "-c", cmd, (char *)NULL);
		_exit(127);
	}
	if (pid < 0)
		return ;
	g_child = pid;
	memset(&g_tail[1], 0, sizeof(g_tail[1]));
	cpy(g_tail[1].path, sizeof(g_tail[1].path), g_ev2);
	g_tail[1].src = 1;
	g_done = 0;
	g_tend = 0;
}

static void	child_poll(void)
{
	int	st;

	if (g_child <= 0)
		return ;
	tail_poll(&g_tail[1]);
	if (waitpid(g_child, &st, WNOHANG) == g_child)
	{
		tail_poll(&g_tail[1]);
		unlink(g_ev2);
		g_child = 0;
		g_done = 1;
		g_tend = now();
		g_tail[1].path[0] = '\0';
		g_phase[0] = '\0';
	}
}

static void	child_kill(void)
{
	if (g_child > 0)
	{
		kill(-g_child, SIGTERM);
		kill(g_child, SIGTERM);
		waitpid(g_child, NULL, 0);
		unlink(g_ev2);
		g_child = 0;
	}
}

/* --- mode watch : un fichier de ton projet change -> on relance ----------------- */
typedef struct
{
	char	name[100];
	time_t	mt;
	long	ns;
}	Mt;

#ifdef __APPLE__
# define MTNS(st) ((st).st_mtimespec.tv_nsec)
#else
# define MTNS(st) ((st).st_mtim.tv_nsec)
#endif

static Mt		g_mt[256];
static int		g_nmt;
static double	g_wnext;

static void	watch_scan(int quiet)
{
	DIR				*d;
	struct dirent	*e;
	struct stat		st;
	char			path[500];
	size_t			l;
	int				i;
	char			unit[60];

	d = opendir(g_projdir);
	if (!d)
		return ;
	unit[0] = '\0';
	while ((e = readdir(d)))
	{
		l = strlen(e->d_name);
		if (l < 2 || l > 90 || !(!strcmp(e->d_name + l - 2, ".c") || !strcmp(e->d_name + l - 2, ".h") || !strcmp(e->d_name, "Makefile")))
			continue ;
		snprintf(path, sizeof(path), "%s/%s", g_projdir, e->d_name);
		if (stat(path, &st) != 0)
			continue ;
		i = 0;
		while (i < g_nmt && strcmp(g_mt[i].name, e->d_name))
			i++;
		if (i == g_nmt)
		{
			if (g_nmt >= 256)
				continue ;
			cpy(g_mt[g_nmt].name, 100, e->d_name);
			g_mt[g_nmt].ns = MTNS(st);
			g_mt[g_nmt++].mt = st.st_mtime;
			continue ;
		}
		if (g_mt[i].mt != st.st_mtime || g_mt[i].ns != MTNS(st))
		{
			g_mt[i].mt = st.st_mtime;
			g_mt[i].ns = MTNS(st);
			src_forget(path);
			if (!quiet)
			{
				if (g_isl && !strncmp(e->d_name, "ft_", 3) && l > 5 && !unit[0])
				{
					snprintf(unit, sizeof(unit), "%.*s", (int)l - 5, e->d_name + 3);
					if (fn_find(unit) < 0)
						unit[0] = '\0';
				}
				if (!unit[0])
					strcpy(unit, "*");
			}
		}
	}
	closedir(d);
	if (!quiet && unit[0])
		rerun(strcmp(unit, "*") ? unit : NULL);
}

/* --- ta fonction (libft) : ft_<nom>.c, du prototype a l'accolade fermante ---------- */
static void	locate(Fn *f)
{
	char		path[600];
	char		pat[80];
	Src			*s;
	int			i;
	int			j;
	char		*q;
	const char	*l;

	if (f->ctried)
		return ;
	f->ctried = 1;
	if (!g_isl || !g_projdir[0])
		return ;
	snprintf(path, sizeof(path), "%.250s/ft_%.40s.c", g_projdir, f->name);
	s = src_get(path);
	if (!s)
		return ;
	snprintf(pat, sizeof(pat), "ft_%.40s(", f->name);
	i = 0;
	while (i < s->n)
	{
		l = s->ln[i];
		q = (l[0] && !strchr(" \t/*#{}", l[0])) ? strstr(l, pat) : NULL;
		if (q && !(q > l && is_id(q[-1])) && l[strlen(l) - 1] != ';' && i + 1 < s->n && s->ln[i + 1][0] == '{')
		{
			f->cs = i + 1;
			f->ce = s->n;
			j = i + 2;
			while (j < s->n)
			{
				if (s->ln[j][0] == '}' && !s->ln[j][1])
				{
					f->ce = j + 1;
					break ;
				}
				j++;
			}
			cpy(f->cfile, sizeof(f->cfile), path);
			return ;
		}
		i++;
	}
}

/* --- demo : evenements fabriques a partir des vrais fichiers de test ------------ */
typedef struct
{
	int		n;
	int		line[160];
	char	txt[160][200];
	char	vars[160][100];
	char	path[200];
}	Script;

static Script	g_sc[MAXFN];

typedef struct
{
	int		fn;
	int		mk;
	int		mtot;
	int		n;
	int		total;
	int		chunk;
	int		mdone;
	double	next;
	int		active;
}	Worker;

static Worker	g_wk[3];
static int		g_next_fn;
static int		g_demo_done;
static double	g_speed = 1.0;
static unsigned	g_rnd = 42;
static char		g_demodir[300];

static unsigned	rnd(void)
{
	g_rnd = g_rnd * 1664525u + 1013904223u;
	return (g_rnd >> 8);
}

static const char	*PART1[] = {"isalpha", "isdigit", "isalnum", "isascii", "isprint", "strlen", "memset", "bzero", "memcpy", "memmove", "strlcpy", "strlcat", "toupper", "tolower", "strchr", "strrchr", "strncmp", "memchr", "memcmp", "strnstr", "atoi", "calloc", "strdup", NULL};
static const char	*PART2[] = {"substr", "strjoin", "strtrim", "split", "itoa", "strmapi", "striteri", "putchar_fd", "putstr_fd", "putendl_fd", "putnbr_fd", NULL};
static const char	*PART3[] = {"lstnew", "lstadd_front", "lstsize", "lstlast", "lstadd_back", "lstdelone", "lstclear", "lstiter", "lstmap", NULL};
static const int	COUNTS[] = {257, 257, 257, 257, 257, 10, 9540, 477, 955, 8705, 248, 744, 257, 257, 1515, 1515, 224, 2727, 30, 829, 31, 13, 13,
	23, 9, 25, 28, 2070, 9, 6, 7, 9, 7, 2064,
	11, 9, 9, 6, 9, 6, 11, 10, 20};

static void	split_args(const char *l, char *expr, char *want)
{
	const char	*p;
	const char	*b;
	const char	*comma;
	const char	*end;
	int			depth;
	int			q;

	expr[0] = want[0] = '\0';
	p = strchr(l, '(');
	if (!p)
		return ;
	b = ++p;
	depth = 1;
	q = 0;
	comma = NULL;
	end = NULL;
	while (*p)
	{
		if (q)
		{
			if (*p == '\\' && p[1])
				p++;
			else if (*p == q)
				q = 0;
		}
		else if (*p == '"' || *p == '\'')
			q = *p;
		else if (*p == '(')
			depth++;
		else if (*p == ')' && --depth == 0)
		{
			end = p;
			break ;
		}
		else if (*p == ',' && depth == 1 && !comma)
			comma = p;
		p++;
	}
	if (!end)
		end = p;
	snprintf(expr, 160, "%.*s", (int)((comma ? comma : end) - b), b);
	if (comma)
	{
		comma++;
		while (*comma == ' ')
			comma++;
		snprintf(want, 160, "%.*s", (int)(end - comma), comma);
	}
}

static void	emit(const char *fmt, ...)
{
	char	buf[MAXLINE];
	va_list	a;

	va_start(a, fmt);
	vsnprintf(buf, sizeof(buf), fmt, a);
	va_end(a);
	handle_line(buf, 0);
}

static void	render_vars(char *dst, const char *raw, int n)
{
	const char	*q;
	int			o;

	dst[0] = '\0';
	q = strchr(raw, '"');
	if (!q)
		return ;
	q++;
	o = 0;
	while (*q && *q != '"' && o < 90)
	{
		if (*q == '%')
		{
			o += snprintf(dst + o, 100 - o, "%d", n % 256);
			q++;
			while (*q && !strchr("dsuxXcpi", *q))
				q++;
			if (*q)
				q++;
			continue ;
		}
		dst[o++] = *q++;
	}
	dst[o] = '\0';
}

static void	demo_load(const char *dir)
{
	int		i;
	char	path[400];
	FILE	*f;
	char	buf[512];
	int		ln;
	Script	*sc;
	int		in_main;
	char	*t;
	char	vars[100];

	i = 0;
	while (i < g_nfn)
	{
		sc = &g_sc[i];
		vars[0] = '\0';
		snprintf(sc->path, sizeof(sc->path), "tests/test_ft_%.40s.c", g_fn[i].name);
		snprintf(path, sizeof(path), "%.250s/test_ft_%.40s.c", dir, g_fn[i].name);
		f = fopen(path, "r");
		ln = 0;
		in_main = 0;
		while (f && fgets(buf, sizeof(buf), f))
		{
			ln++;
			trim(buf);
			t = buf;
			while (*t == '\t' || *t == ' ')
				t++;
			if (strstr(t, "main("))
				in_main = 1;
			if (in_main && !strncmp(t, "info(", 5))
				snprintf(vars, sizeof(vars), "%.99s", t + 5);
			if (in_main && sc->n < 160 && (!strncmp(t, "CHECK", 5) || !strncmp(t, "NO_CRASH", 8)))
			{
				sc->line[sc->n] = ln;
				snprintf(sc->txt[sc->n], 200, "%.199s", t);
				snprintf(sc->vars[sc->n], 100, "%s", vars);
				sc->n++;
			}
		}
		if (f)
			fclose(f);
		if (!sc->n)
		{
			sc->line[0] = 1;
			snprintf(sc->txt[0], 200, "CHECK_INT(ft_%.40s(0), 0);", g_fn[i].name);
			sc->n = 1;
		}
		i++;
	}
}

static void	demo_init(const char *dir, double speed)
{
	int			i;
	const char	**p;
	const char	*names[] = {"libc", "additionnelles", "listes"};
	char		*q;
	char		root[300];

	g_speed = speed;
	snprintf(g_demodir, sizeof(g_demodir), "%.290s", dir);
	snprintf(root, sizeof(root), "%.290s", dir);
	if ((q = strrchr(root, '/')))
		*q = '\0';
	else
		snprintf(root, sizeof(root), ".");
	emit("hello\tlibft\t~/libft\taddress,undefined\t%s\t%s", g_projdir[0] ? g_projdir : "-", root);
	emit("layout\tgrid");
	i = 0;
	while (i < 3)
	{
		emit("group\t%s", names[i]);
		p = (i == 0) ? PART1 : (i == 1) ? PART2 : PART3;
		while (*p)
			emit("fn\t%s", *p++);
		i++;
	}
	emit("pre\tok\tfichiers et libft.h : noms, casse, compilation, garde d'inclusion");
	emit("pre\tok\tMakefile et depot : regles, pas de relink, README");
	demo_load(dir);
}

static void	demo_tick(void)
{
	int			i;
	Worker		*w;
	Script		*sc;
	char		expr[240];
	char		want[200];
	char		vars[100];
	double		t;
	double		dur;
	const char	*nm;
	int			pos;

	t = now();
	i = 0;
	while (i < 3)
	{
		w = &g_wk[i++];
		if (!w->active && g_next_fn < g_nfn && t >= w->next)
		{
			w->fn = g_next_fn++;
			w->active = 1;
			w->mk = 0;
			w->mdone = 0;
			w->n = 0;
			w->total = w->fn < 43 ? COUNTS[w->fn] : 20;
			dur = (0.5 + w->total / 2600.0) / g_speed;
			if (dur > 2.4 / g_speed)
				dur = 2.4 / g_speed;
			w->chunk = (int)(w->total / (dur / 0.07));
			if (w->chunk < 1)
				w->chunk = 1;
			nm = g_fn[w->fn].name;
			emit("start\t%s", nm);
			if (!strcmp(nm, "strmapi") || !strcmp(nm, "striteri"))
			{
				emit("skip\t%s\tpas encore codee", nm);
				w->active = 0;
				w->next = t + 0.12;
				continue ;
			}
			w->next = t + 0.08 + (rnd() % 120) / 1000.0;
		}
		if (!w->active || t < w->next)
			continue ;
		nm = g_fn[w->fn].name;
		sc = &g_sc[w->fn];
		if (w->mk > 0)
		{
			if (w->mk > w->mtot)
			{
				w->mk = 0;
				w->mdone = 1;
				w->next = t + 0.05 / g_speed;
				continue ;
			}
			emit("inject\t%s\tmalloc\t%d\t%d", nm, w->mk, w->mtot);
			w->mk++;
			w->next = t + 0.08 / g_speed;
			continue ;
		}
		if (w->n >= w->total)
		{
			emit("fin\t%s\t0\t%d", nm, w->total);
			emit("ok\t%s\t%d", nm, w->total);
			w->active = 0;
			w->next = t + 0.05;
			continue ;
		}
		w->n += w->chunk;
		if (w->n > w->total)
			w->n = w->total;
		pos = (int)((long)(w->n - 1) * sc->n / w->total);
		split_args(sc->txt[pos], expr, want);
		render_vars(vars, sc->vars[pos], w->n);
		if (!strcmp(nm, "strjoin") && w->n >= 4)
		{
			int		k;
			int		bad;
			int		al;
			Fn		*sf;
			Src		*sr;

			sf = &g_fn[w->fn];
			locate(sf);
			al = 0;
			bad = 0;
			if (sf->cs && (sr = src_get(sf->cfile)))
			{
				k = sf->cs;
				while (k <= sf->ce)
				{
					if (!al && (strstr(sr->ln[k - 1], "malloc(") || strstr(sr->ln[k - 1], "calloc(")))
						al = k;
					if (strstr(sr->ln[k - 1], "strlcpy(") || strstr(sr->ln[k - 1], "strcpy(") || strstr(sr->ln[k - 1], "memcpy("))
						bad = k;
					k++;
				}
			}
			if (!bad)
				bad = sf->cs + 3;
			emit("fin\t%s\t42\t%d", nm, w->n);
			emit("ko\t%s\t%s\t%d\t%s\t-\t-\tsanitizer\tft_%s.c\t%d\t%d\tAddressSanitizer : heap-buffer-overflow|ecriture de 1 octet apres la fin du bloc", nm, sc->path, sc->line[pos], expr, nm, bad, al);
			w->active = 0;
			w->next = t + 0.05;
			continue ;
		}
		if (!strcmp(nm, "substr") && w->n >= 6)
		{
			Fn	*sf = &g_fn[w->fn];
			Src	*sr;
			char	spec[400];
			int	k;

			locate(sf);
			spec[0] = '\0';
			if (sf->cs && (sr = src_get(sf->cfile)))
			{
				k = sf->cs + 1;
				while (k <= sf->ce)
				{
					if (sr->ln[k - 1][0] && strcmp(sr->ln[k - 1], "{") && strcmp(sr->ln[k - 1], "}"))
						snprintf(spec + strlen(spec), sizeof(spec) - strlen(spec), "%s%d=%d", spec[0] ? "," : "", k, k < sf->cs + 11 ? 1 : 0);
					k++;
				}
			}
			emit("fin\t%s\t1\t%d", nm, w->n);
			emit("ko\t%s\t%s\t%d\t%s\t\"hel\"\t%s\tvalue\t-\t0\t0\t-", nm, sc->path, sc->line[pos], expr, want[0] ? want : "\"\"");
			if (sf->cs)
				emit("cov\t%s\tft_%s.c\t%s", nm, nm, spec);
			w->active = 0;
			w->next = t + 0.05;
			continue ;
		}
		emit("check\t%s\t%d\t%d\t%s\t%d\t%s\t%s\t%s\t%s", nm, w->n, w->total, sc->path, sc->line[pos], expr, want[0] ? want : "vrai", want[0] ? want : "", vars);
		if (!w->mdone && strstr(sc->txt[pos], "MALLOC_FAIL"))
		{
			w->mk = 1;
			w->mtot = 5 + (int)(rnd() % 9);
		}
		w->next = t + 0.07;
	}
	if (!g_demo_done && g_next_fn >= g_nfn && !g_wk[0].active && !g_wk[1].active && !g_wk[2].active)
	{
		g_demo_done = 1;
		emit("done\t40\t2\t2");
	}
}

/* --- rendu ----------------------------------------------------------------- */
static char	g_cur[MAXROW][MAXLINE];
static char	g_prev[MAXROW][MAXLINE];

static const char	*SPIN[] = {"⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"};

static const char	*spin(void)
{
	return (SPIN[(int)(now() * 14) % 10]);
}

static void	fmt_time(char *dst, double s)
{
	if (s < 0)
		s = 0;
	snprintf(dst, 16, "%02d:%04.1f", (int)(s / 60), s - 60 * (int)(s / 60));
}

static void	count(int *ok, int *ko, int *skip, int *run)
{
	int	i;

	*ok = *ko = *skip = *run = 0;
	i = 0;
	while (i < g_nfn)
	{
		*ok += g_fn[i].st == S_OK;
		*ko += g_fn[i].st == S_KO;
		*skip += g_fn[i].st == S_SKIP;
		*run += g_fn[i].st == S_RUN;
		i++;
	}
}

/* nom lisible d'une unite : ft_split (libft), files @ 42 (gnl), d (printf) */
static void	dname(char *dst, size_t cap, const Fn *f)
{
	if (g_matrix && f->row[0])
		snprintf(dst, cap, "%s @ %s", f->row, f->col);
	else if (g_isl)
		snprintf(dst, cap, "ft_%s", f->name);
	else
		snprintf(dst, cap, "%s", f->name);
}

/* la fonction du projet que le test appelle (pile) */
static void	entry_fn(char *dst, size_t cap, const Fn *f)
{
	if (g_isl)
		snprintf(dst, cap, "ft_%s", f->name);
	else if (!strcmp(g_proj, "gnl"))
		snprintf(dst, cap, "get_next_line");
	else if (!strcmp(g_proj, "printf"))
		snprintf(dst, cap, "ft_printf");
	else
		snprintf(dst, cap, "%s", f->name);
}

static void	short_label(char *dst, const char *c)
{
	long	v;

	v = atol(c);
	if (strlen(c) > 4 && v >= 1000000 && v % 1000000 == 0)
		snprintf(dst, 24, "%ldM", v % 1000 == 0 ? v / 1000000 : 0L);
	else if (strlen(c) > 3 && v >= 1000 && v % 1000 == 0)
		snprintf(dst, 24, "%ldk", v / 1000);
	else
		snprintf(dst, 24, "%.6s", c);
}

/* une case : symbole d'etat (+ nom si name != NULL), rembourrage a cw colonnes */
static void	cell_str(char *cell, int i, int cw, int with_name)
{
	Fn			*f;
	const char	*sym;
	const char	*col;
	const char	*nc;
	double		since;
	int			pad;
	const char	*nm;

	f = &g_fn[i];
	nm = with_name ? f->name : "";
	sym = "·";
	col = DIM;
	nc = DIM;
	if (f->st == S_RUN)
	{
		sym = spin();
		col = YEL BOLD;
		nc = BOLD;
	}
	else if (f->st == S_OK)
	{
		sym = "✓";
		col = GRN;
		nc = "";
	}
	else if (f->st == S_KO)
	{
		since = now() - f->t1;
		sym = (f->t1 > 0 && since < 1.2 && (int)(since * 6) % 2) ? " " : "✗";
		col = RED BOLD;
		nc = RED;
	}
	else if (f->st == S_SKIP)
	{
		sym = "-";
		col = YEL;
		nc = DIM;
	}
	cell[0] = '\0';
	ap(cell, "%s%s%s%s%s" RST, i == g_sel ? REV : "", col, sym, with_name ? " " : "", "");
	ap(cell, "%s%s%s", i == g_sel ? REV : "", nc, nm);
	pad = cw - 1 - (with_name ? 1 + (int)strlen(nm) : 0);
	while (pad-- > 0)
		ap(cell, " ");
	ap(cell, RST);
}

static void	ko_line(char *dst, const Fn *f)
{
	dst[0] = '\0';
	if (!strcmp(f->kind, "value"))
		ap(dst, "   attendu " GRN "%s" RST "  obtenu " RED "%s" RST, f->want, f->got);
	else if (f->msg[0])
	{
		char	m[200];
		char	*bar;

		cpy(m, sizeof(m), f->msg);
		bar = strchr(m, '|');
		if (bar)
			*bar = '\0';
		ap(dst, "   " RED "%s" RST, m);
	}
	else
		ap(dst, "   " RED "%s" RST, !strcmp(f->kind, "timeout") ? "timeout (boucle infinie ?)" : !strcmp(f->kind, "crash") ? "plantage (segfault, abort)" : !strcmp(f->kind, "compile") ? "ne compile pas" : !strcmp(f->kind, "file") ? "non conforme au sujet" : f->kind);
}

/* panneau de gauche : en-tete, verifications, grille ou matrice, progression, KO */
static int	draw_left(char L[][MAXLINE], int LW, int H)
{
	int		r;
	int		i;
	int		g;
	int		cw;
	int		cols;
	int		c;
	int		ok;
	int		ko;
	int		skip;
	int		run;
	char	tm[16];
	char	cell[MAXLINE];
	int		maxl;
	int		budget;
	double	e;

	r = 0;
	count(&ok, &ko, &skip, &run);
	e = (g_done ? g_tend : now()) - g_t0;
	fmt_time(tm, e);
	if (g_virtual >= 1000)
		snprintf(tm, sizeof(tm), "--:--");
	L[r][0] = '\0';
	ap(L[r], " " BOLD "%s_test" RST DIM "  %s" RST "%s", g_proj, g_shown, g_demo ? "  " YEL "demo : KO mis en scene" RST : "");
	r++;
	{
		char	left[MAXLINE];

		left[0] = '\0';
		ap(left, DIM " sanitizers " RST "%s", g_san);
		L[r][0] = '\0';
		ap(L[r], "%s", left);
		i = LW - vis(left) - (int)strlen(tm) - 1;
		while (i-- > 0)
			ap(L[r], " ");
		ap(L[r], BOLD "%s" RST, tm);
	}
	r++;
	L[r][0] = '\0';
	ap(L[r], DIM);
	i = 0;
	while (i++ < LW)
		ap(L[r], "─");
	ap(L[r], RST);
	r++;
	/* verifications avant les tests (fichiers, header, Makefile) : les KO d'abord */
	i = 0;
	c = 0;
	while (i < g_npre && c < 4 && r < H - 14)
	{
		if (!g_pre[i].ok)
		{
			L[r][0] = '\0';
			ap(L[r], " " RED BOLD "✗" RST " %s", g_pre[i].t);
			r++;
			c++;
		}
		i++;
	}
	i = 0;
	while (i < g_npre && c < 4 && r < H - 14)
	{
		if (g_pre[i].ok)
		{
			L[r][0] = '\0';
			ap(L[r], " " GRN "✓" RST DIM " %s" RST, g_pre[i].t);
			r++;
			c++;
		}
		i++;
	}
	if (!g_done && (g_phase[0] || !g_nfn))
	{
		L[r][0] = '\0';
		ap(L[r], " " YEL "%s" RST " %s", spin(), g_phase[0] ? g_phase : "en attente du testeur...");
		r++;
	}
	if (g_npre || g_phase[0] || !g_nfn)
	{
		L[r][0] = '\0';
		r++;
	}
	budget = H - 11;
	if (g_matrix && g_nrows && g_ncols)
	{
		/* matrice : une ligne par test, une colonne par BUFFER_SIZE */
		int		rl;
		int		col_w;
		char	lab[24];

		rl = 0;
		i = 0;
		while (i < g_nrows)
		{
			if ((int)strlen(g_rows[i]) > rl)
				rl = (int)strlen(g_rows[i]);
			i++;
		}
		col_w = (LW - rl - 3) / g_ncols;
		if (col_w > 6)
			col_w = 6;
		if (col_w < 3)
			col_w = 3;
		L[r][0] = '\0';
		ap(L[r], " " DIM "%-*s" RST, rl + 1, "");
		c = 0;
		while (c < g_ncols)
		{
			short_label(lab, g_cols[c]);
			ap(L[r], DIM "%-*s" RST, col_w, lab);
			c++;
		}
		r++;
		i = 0;
		while (i < g_nrows && r < budget)
		{
			L[r][0] = '\0';
			ap(L[r], " %-*s ", rl, g_rows[i]);
			c = 0;
			while (c < g_ncols)
			{
				if (g_mat[i][c] >= 0)
				{
					cell_str(cell, g_mat[i][c], col_w, 0);
					ap(L[r], "%s", cell);
				}
				else
					ap(L[r], DIM "%-*s" RST, col_w, " ");
				c++;
			}
			r++;
			i++;
		}
		g_gridcols = g_ncols;
	}
	else
	{
		maxl = 0;
		i = 0;
		while (i < g_nfn)
		{
			if ((int)strlen(g_fn[i].name) > maxl)
				maxl = (int)strlen(g_fn[i].name);
			i++;
		}
		cw = maxl + 4;
		cols = (LW - 1) / cw;
		if (cols < 1)
			cols = 1;
		g_gridcols = cols;
		g = 0;
		while (g < (g_ngrp ? g_ngrp : 1))
		{
			if (r >= budget)
				break ;
			if (g)
			{
				L[r][0] = '\0';
				r++;
			}
			if (g_ngrp)
			{
				L[r][0] = '\0';
				ap(L[r], " " DIM "%s" RST, g_grp[g]);
				r++;
			}
			c = 0;
			i = 0;
			while (i < g_nfn)
			{
				if (g_fn[i].grp == g)
				{
					if (c == 0 && r >= budget)
						break ;
					if (c == 0)
						L[r][0] = '\0';
					cell_str(cell, i, cw, 1);
					ap(L[r], " %s", cell);
					if (++c == cols)
					{
						c = 0;
						r++;
					}
				}
				i++;
			}
			if (c)
				r++;
			g++;
		}
	}
	/* progression */
	{
		int		w;
		int		fill;
		int		done;
		char	buf[MAXLINE];

		done = ok + ko + skip;
		w = LW - 46;
		if (w > 26)
			w = 26;
		if (w < 8)
			w = 8;
		fill = g_nfn ? done * w / g_nfn : 0;
		L[r][0] = '\0';
		r++;
		L[r][0] = '\0';
		buf[0] = '\0';
		ap(buf, " ");
		i = 0;
		while (i < w)
		{
			ap(buf, "%s%s" RST, i < fill ? (ko ? YEL : GRN) : DIM, i < fill ? "▰" : "▱");
			i++;
		}
		ap(L[r], "%s  %d/%d   " GRN "✓ %d" RST "  " RED "✗ %d" RST "  " DIM "- %d" RST, buf, done, g_nfn, ok, ko, skip);
		if (run)
			ap(L[r], "   " YEL "%s %d en cours" RST, spin(), run);
		else if (g_done)
			ap(L[r], "   " DIM "termine" RST);
		r++;
	}
	/* echec force de l'unite suivie */
	{
		int	d;

		d = g_sel >= 0 ? g_sel : g_focus;
		L[r][0] = '\0';
		r++;
		L[r][0] = '\0';
		if (d >= 0 && g_fn[d].mk > 0 && g_fn[d].st == S_RUN)
		{
			ap(L[r], " " DIM "injection %s  " RST BOLD "%s" RST "  ", g_fn[d].mkind[0] ? g_fn[d].mkind : "malloc", g_fn[d].name);
			i = 1;
			while ((g_fn[d].mtot ? i <= g_fn[d].mtot : i <= g_fn[d].mk) && i < 40)
			{
				ap(L[r], "%s" RST, i < g_fn[d].mk ? RED "■" : i == g_fn[d].mk ? YEL BOLD "▪" : DIM "□");
				i++;
			}
			ap(L[r], "  %d%s%d", g_fn[d].mk, g_fn[d].mtot ? "/" : "", g_fn[d].mtot ? g_fn[d].mtot : 0);
		}
		else
			ap(L[r], " " DIM "injection d'echecs  rien en cours" RST);
		r++;
	}
	/* les KO */
	L[r][0] = '\0';
	r++;
	i = 0;
	c = 0;
	while (i < g_nfn && r < H - 3)
	{
		if (g_fn[i].st == S_KO && c < 4)
		{
			char	nm[100];

			dname(nm, sizeof(nm), &g_fn[i]);
			L[r][0] = '\0';
			ap(L[r], " " RED BOLD "✗ %s" RST DIM "  %s" RST, nm, g_fn[i].ufile[0] && g_fn[i].uline ? "" : "");
			if (g_fn[i].ufile[0] && g_fn[i].uline)
				ap(L[r], DIM "%s:%d" RST, g_fn[i].ufile, g_fn[i].uline);
			else if (g_fn[i].file[0])
				ap(L[r], DIM "%s:%d" RST, g_fn[i].file, g_fn[i].line);
			r++;
			if (r < H - 3)
			{
				L[r][0] = '\0';
				ko_line(L[r], &g_fn[i]);
				r++;
			}
			c++;
		}
		i++;
	}
	return (r);
}

/* --- panneau du debugger --------------------------------------------------- */
typedef struct
{
	char	(*R)[MAXLINE];
	int		r;
	int		in;
}	PN;

static void	prow(PN *p, const char *fmt, ...)
{
	char	buf[MAXLINE];
	char	code[MAXLINE];
	va_list	a;

	buf[0] = '\0';
	va_start(a, fmt);
	vsnprintf(buf, sizeof(buf), fmt, a);
	va_end(a);
	clipad(code, buf, p->in);
	p->R[p->r][0] = '\0';
	ap(p->R[p->r], DIM "│ " RST "%s" DIM " │" RST, code);
	p->r++;
}

static void	psep(PN *p)
{
	char	buf[MAXLINE];
	int		i;

	buf[0] = '\0';
	ap(buf, DIM);
	i = 0;
	while (i++ < p->in)
		ap(buf, "─");
	ap(buf, RST);
	prow(p, "%s", buf);
}

/* chaine avec la partie qui differe de l'autre mise en evidence (prefixe et suffixe communs mis de cote) */
static void	diffstr(char *dst, const char *a, const char *b, const char *base, const char *bg)
{
	int	la;
	int	lb;
	int	p;
	int	sx;
	int	i;

	la = (int)strlen(a);
	lb = (int)strlen(b);
	p = 0;
	while (p < la && p < lb && a[p] == b[p])
		p++;
	sx = 0;
	while (sx < la - p && sx < lb - p && a[la - 1 - sx] == b[lb - 1 - sx])
		sx++;
	dst[0] = '\0';
	ap(dst, "%s", base);
	i = 0;
	while (i < p && i < 150)
		ap(dst, "%c", a[i++]);
	if (la - sx == p)
		ap(dst, "%s▏" RST "%s", bg, base);
	else
	{
		ap(dst, "%s", bg);
		while (i < la - sx && i < 150)
			ap(dst, "%c", a[i++]);
		ap(dst, RST "%s", base);
	}
	i = la - sx;
	while (i < la && i < 150)
		ap(dst, "%c", a[i++]);
	ap(dst, RST);
}

static int	cov_get(const Fn *f, int line)
{
	int	i;

	i = 0;
	while (i < f->ncov)
	{
		if (f->covl[i] == line)
			return (f->covc[i]);
		i++;
	}
	return (-1);
}

/* ce qu'on montre dans l'onglet « ta fonction » : fichier, plage de lignes, ligne fautive */
static int	code_target(Fn *f, char *path, int *lo, int *hi, int *mark)
{
	const char	*uf;
	char		base[120];
	const char	*sl;

	path[0] = '\0';
	*lo = *hi = *mark = 0;
	uf = f->covfile[0] ? f->covfile : f->ufile;
	if (uf[0] && g_projdir[0])
		snprintf(path, 600, "%.250s/%.250s", g_projdir, uf);
	else if (g_isl)
	{
		locate(f);
		if (!f->cs)
			return (0);
		cpy(path, 600, f->cfile);
		*lo = f->cs;
		*hi = f->ce;
		return (1);
	}
	else
		return (0);
	*mark = (f->st == S_KO && f->uline > 0) ? f->uline : 0;
	sl = strrchr(uf, '/');
	cpy(base, sizeof(base), sl ? sl + 1 : uf);
	if (g_isl && !strncmp(base, "ft_", 3) && !strncmp(base + 3, f->name, strlen(f->name)))
	{
		locate(f);
		if (f->cs)
		{
			*lo = f->cs;
			*hi = f->ce;
			return (1);
		}
	}
	*lo = *mark ? *mark - 7 : 1;
	if (!*mark && f->ncov)
	{
		int	k;
		int	first;

		first = f->covl[0];
		k = 0;
		while (k < f->ncov && f->covc[k] != 0)
			k++;
		*lo = (k < f->ncov ? f->covl[k] : first) - 3;
	}
	if (*lo < 1)
		*lo = 1;
	*hi = *lo + 80;
	return (1);
}

static void	draw_code(PN *p, Fn *f, int view)
{
	char	path[600];
	char	buf[MAXLINE];
	char	code[MAXLINE];
	Src		*src;
	int		lo;
	int		hi;
	int		mark;
	int		alloc;
	int		from;
	int		span;
	int		i;
	int		has;
	const char	*bn;

	span = view ? 14 : 10;
	buf[0] = '\0';
	if (view)
	{
		has = code_target(f, path, &lo, &hi, &mark);
		src = has ? src_get(path) : NULL;
		alloc = f->st == S_KO ? f->aline : 0;
		bn = strrchr(path, '/');
		ap(buf, " " DIM "test" RST "  " REV " ta fonction " RST "  " DIM);
		if (src)
			ap(buf, "%s:%d-%d", bn ? bn + 1 : path, lo, hi < src->n ? hi : src->n);
		else if (has)
			ap(buf, "%s introuvable", bn ? bn + 1 : path);
		else
			ap(buf, "pas de fichier de ton code pour ce KO");
		ap(buf, RST);
		from = lo;
		if (hi - lo + 1 > span)
		{
			from = (mark ? mark : lo) - 6;
			if (from < lo)
				from = lo;
			if (from + span - 1 > hi)
				from = hi - span + 1;
		}
		if (src && from + span - 1 > src->n)
			from = src->n - span + 1;
		from += g_cscroll;
		if (src && from + span - 1 > src->n)
			from = src->n - span + 1;
		if (from < 1)
			from = 1;
	}
	else
	{
		src = f->file[0] ? src_get(f->file) : NULL;
		mark = f->line;
		alloc = 0;
		hi = src ? src->n : 0;
		from = mark - 4;
		if (from < 1)
			from = 1;
		ap(buf, " " REV " test " RST "  " DIM "ta fonction" RST "   " DIM "%s:%d" RST, f->file[0] ? f->file : "?", f->line);
	}
	prow(p, "%s", buf);
	i = from;
	while (i < from + span)
	{
		if (src && i >= 1 && i <= hi && i <= src->n)
		{
			int	cv;

			hl(code, src->ln[i - 1]);
			cv = (view && f->ncov) ? cov_get(f, i) : -2;
			buf[0] = '\0';
			if (i == mark)
				ap(buf, "%s%s▶%3d " RST, f->st == S_KO ? BGR : BGL, f->st == S_KO ? RED BOLD : YEL BOLD, i);
			else if (i == alloc)
				ap(buf, CYA "◆" DIM "%3d " RST, i);
			else
				ap(buf, DIM " %3d " RST, i);
			if (cv >= 0)
			{
				if (cv == 0)
					ap(buf, RED "  ░ " RST);
				else
					{
					char	xb[16];

					snprintf(xb, sizeof(xb), "x%d", cv);
					ap(buf, GRN "%3s " RST, cv > 99 ? "99+" : xb);
				}
			}
			else if (cv == -1)
				ap(buf, "    ");
			if (i == mark)
				ap(buf, "%s", f->st == S_KO ? BGR : BGL);
			ap(buf, "%s", code);
			prow(p, "%s", buf);
		}
		else
			prow(p, "");
		i++;
	}
}

static int	draw_right(char R[][MAXLINE], int RW, int H)
{
	PN			P;
	int			d;
	Fn			*f;
	char		buf[MAXLINE];
	char		tm[16];
	char		nm[100];
	char		ef[100];
	int			i;
	int			view;

	P.R = R;
	P.r = 0;
	P.in = RW - 4;
	d = g_sel >= 0 ? g_sel : g_focus;
	if (d < 0 && g_nfn)
		d = 0;
	f = d >= 0 ? &g_fn[d] : NULL;
	R[0][0] = '\0';
	ap(R[0], DIM "┌ " RST BOLD "debugger" RST DIM " ");
	i = RW - 12;
	if (g_watch)
	{
		ap(R[0], RST YEL "watch" RST DIM " ");
		i -= 6;
	}
	while (i-- > 0)
		ap(R[0], "─");
	ap(R[0], "┐" RST);
	P.r = 1;
	if (!f)
		prow(&P, DIM "en attente des evenements..." RST);
	else
	{
		dname(nm, sizeof(nm), f);
		fmt_time(tm, (f->st == S_RUN ? now() : f->t1) - f->t0);
		buf[0] = '\0';
		{
			char	rt[200];
			char	st[200];

			if (f->st == S_RUN)
				snprintf(st, sizeof(st), YEL BOLD "%s" RST " %s", spin(), nm);
			else if (f->st == S_OK)
				snprintf(st, sizeof(st), GRN BOLD "✓" RST " %s", nm);
			else if (f->st == S_KO)
				snprintf(st, sizeof(st), RED BOLD "✗" RST " %s", nm);
			else if (f->st == S_SKIP)
				snprintf(st, sizeof(st), YEL "-" RST " %s", nm);
			else
				snprintf(st, sizeof(st), DIM "·" RST " %s", nm);
			ap(buf, BOLD "%s" RST, st);
			if (f->st == S_PEND)
				snprintf(rt, sizeof(rt), DIM "en attente" RST);
			else if (f->st == S_SKIP)
				snprintf(rt, sizeof(rt), YEL "pas codee" RST);
			else if (f->st == S_KO)
				snprintf(rt, sizeof(rt), RED "point d'arret" RST DIM "  %s" RST, tm);
			else if (f->total)
				snprintf(rt, sizeof(rt), DIM "test %d/%d  " RST "%s", f->n, f->total, tm);
			else
				snprintf(rt, sizeof(rt), DIM "test %d  " RST "%s", f->n, tm);
			i = P.in - vis(buf) - vis(rt);
			while (i-- > 0)
				ap(buf, " ");
			ap(buf, "%s", rt);
		}
		prow(&P, "%s", buf);
		{
			char	oth[200];
			int		k;
			int		cnt;

			oth[0] = '\0';
			cnt = 0;
			k = 0;
			while (k < g_nfn)
			{
				if (k != d && g_fn[k].st == S_RUN && cnt < 3)
				{
					ap(oth, "%s%s", cnt ? ", " : "", g_fn[k].name);
					cnt++;
				}
				k++;
			}
			if (cnt && f->st == S_RUN)
				prow(&P, DIM "en parallele : %s" RST, oth);
			else
				prow(&P, "");
		}
		{
			char	cp[600];
			int		a;
			int		b;
			int		c;

			view = g_view >= 0 ? g_view : (f->st == S_KO && code_target(f, cp, &a, &b, &c));
		}
		draw_code(&P, f, view);
		psep(&P);
		/* ce qui est compare */
		if (f->st == S_KO && !strcmp(f->kind, "sanitizer"))
		{
			char	m1[200];
			char	*m2;

			cpy(m1, sizeof(m1), f->msg[0] ? f->msg : "sanitizer");
			m2 = strchr(m1, '|');
			if (m2)
				*m2++ = '\0';
			prow(&P, RED BOLD "✗ %s" RST, m1);
			prow(&P, DIM "%s" RST, m2 ? m2 : "");
			if (f->aline)
				prow(&P, RED "▶" RST " ligne %d   " CYA "◆" RST " bloc alloue ligne %d", f->uline, f->aline);
			else
				prow(&P, RED "▶" RST " ligne %d de ton code", f->uline);
			prow(&P, DIM "declenche par " RST "%s", f->expr);
		}
		else if (f->st == S_KO && !strcmp(f->kind, "value"))
		{
			char	a[MAXLINE];

			prow(&P, DIM "expr    " RST "%s", f->expr);
			diffstr(a, f->got, f->want, RED BOLD, "\033[48;5;88m\033[97m");
			prow(&P, DIM "obtenu  " RST "%s", a);
			diffstr(a, f->want, f->got, GRN BOLD, "\033[48;5;22m\033[97m");
			prow(&P, DIM "attendu " RST "%s", a);
			if (f->ncov)
				prow(&P, RED "✗ different" RST DIM "  x = fois executee, ░ = jamais atteinte" RST);
			else
				prow(&P, RED "✗ different" RST DIM "  pas de ligne unique en cause" RST);
		}
		else if (f->st == S_KO)
		{
			char	m1[200];
			char	*m2;

			cpy(m1, sizeof(m1), f->msg[0] ? f->msg : "");
			m2 = strchr(m1, '|');
			if (m2)
				*m2++ = '\0';
			if (!m1[0])
				cpy(m1, sizeof(m1), !strcmp(f->kind, "timeout") ? "timeout : boucle infinie ?" : !strcmp(f->kind, "crash") ? "plantage : segfault, abort" : !strcmp(f->kind, "compile") ? "ne compile pas" : "non conforme au sujet");
			prow(&P, RED BOLD "✗ %s" RST, m1);
			prow(&P, DIM "%s" RST, m2 ? m2 : "");
			if (f->ufile[0] && f->uline)
				prow(&P, RED "▶" RST " %s:%d", f->ufile, f->uline);
			else
				prow(&P, "");
			prow(&P, DIM "declenche par " RST "%s", f->expr[0] ? f->expr : "-");
		}
		else if (f->st == S_SKIP)
		{
			prow(&P, YEL "- %s" RST, f->msg[0] ? f->msg : "pas encore codee");
			prow(&P, "");
			prow(&P, "");
			prow(&P, "");
		}
		else if (f->st == S_RUN && f->expr[0])
		{
			prow(&P, DIM "expr    " RST "%s", f->expr);
			prow(&P, DIM "obtenu  " RST "%s", f->got);
			prow(&P, DIM "attendu " RST "%s", f->want);
			if (f->vars[0])
				prow(&P, DIM "locales " RST VIO "%s" RST, f->vars);
			else
				prow(&P, DIM "%s en cours..." RST, spin());
		}
		else if (f->st == S_OK)
		{
			prow(&P, DIM "expr    " RST "%s", f->expr);
			prow(&P, DIM "obtenu  " RST "%s", f->got);
			prow(&P, DIM "attendu " RST "%s", f->want);
			prow(&P, GRN "✓ %d verifications egales" RST, f->n);
		}
		else
		{
			prow(&P, "");
			prow(&P, "");
			prow(&P, "");
			prow(&P, "");
		}
		if (f->st == S_RUN && f->mk > 0)
		{
			buf[0] = '\0';
			ap(buf, YEL "echec force" RST " %s n°%d%s%d  ", f->mkind[0] ? f->mkind : "malloc", f->mk, f->mtot ? "/" : "", f->mtot);
			i = 1;
			while ((f->mtot ? i <= f->mtot : i <= f->mk) && i < 24)
			{
				ap(buf, "%s" RST, i < f->mk ? RED "■" : i == f->mk ? YEL BOLD "▪" : DIM "□");
				i++;
			}
			prow(&P, "%s", buf);
			prow(&P, DIM "renvoie NULL ? rien de fuite ? (ASan)" RST);
		}
		else
		{
			prow(&P, DIM "echecs forces : aucun en cours" RST);
			prow(&P, "");
		}
		psep(&P);
		prow(&P, DIM "pile" RST);
		if (f->st == S_RUN || f->st == S_KO)
		{
			entry_fn(ef, sizeof(ef), f);
			if (f->st == S_KO && f->uline)
				prow(&P, " " DIM "#0" RST " " CYA "%s()" RST DIM "  %s:" RST RED "%d" RST, ef, f->ufile[0] ? f->ufile : "ton code", f->uline);
			else
				prow(&P, " " DIM "#0" RST " " CYA "%s()" RST DIM "  ton code" RST, ef);
			prow(&P, " " DIM "#1" RST " main()" DIM "  %s:%d" RST, f->file[0] ? f->file : "?", f->line);
			prow(&P, " " DIM "#2" RST " b42 " DIM "(un processus par test, 5 s max)" RST);
		}
		else
		{
			prow(&P, DIM " (le test est termine)" RST);
			prow(&P, "");
			prow(&P, "");
		}
		psep(&P);
		prow(&P, DIM "journal" RST);
		{
			int	k;

			k = g_ntrace > 6 ? g_ntrace - 6 : 0;
			while (k < g_ntrace && P.r < H - 3)
			{
				prow(&P, " " GRN "✓" RST DIM " %s" RST, g_trace[k % 10]);
				k++;
			}
		}
	}
	while (P.r < H - 2)
		prow(&P, "");
	R[P.r][0] = '\0';
	ap(R[P.r], DIM "└");
	i = RW - 2;
	while (i-- > 0)
		ap(R[P.r], "─");
	ap(R[P.r], "┘" RST);
	P.r++;
	return (P.r);
}

static void	render(void)
{
	static char	L[MAXROW][MAXLINE];
	static char	R[MAXROW][MAXLINE];
	int			H;
	int			W;
	int			LW;
	int			RW;
	int			row;
	int			show_dbg;
	char		tmp[MAXLINE];
	char		tmp2[MAXLINE];

	H = g_H > MAXROW ? MAXROW : g_H;
	W = g_W;
	memset(g_cur, 0, sizeof(g_cur));
	if (W < 60 || H < 20)
	{
		snprintf(g_cur[0], MAXLINE, " Terminal trop petit (60x20 minimum, %dx%d)", W, H);
		return ;
	}
	show_dbg = W >= 100;
	RW = show_dbg ? (W * 42 / 100 > 56 ? 56 : W * 42 / 100) : 0;
	LW = show_dbg ? W - RW - 1 : W;
	memset(L, 0, sizeof(L));
	memset(R, 0, sizeof(R));
	if (!show_dbg && g_detail)
	{
		draw_right(R, W, H);
		row = 0;
		while (row < H - 1)
		{
			clipad(g_cur[row], R[row], W);
			row++;
		}
	}
	else
	{
		draw_left(L, LW, H);
		if (show_dbg)
			draw_right(R, RW, H);
		row = 0;
		while (row < H - 1)
		{
			clipad(tmp, L[row], LW);
			if (show_dbg)
			{
				clipad(tmp2, R[row], RW);
				snprintf(g_cur[row], MAXLINE, "%.2000s %.2000s", tmp, tmp2);
			}
			else
				snprintf(g_cur[row], MAXLINE, "%.2000s", tmp);
			row++;
		}
	}
	tmp[0] = '\0';
	ap(tmp, DIM " ←↑↓→ choisir   c test / ta fonction   r relancer   w watch%s   Echap suivre   q quitter%s" RST, g_watch ? " (actif)" : "", show_dbg ? "" : "   Entree detail");
	clipad(g_cur[H - 1], tmp, W);
}

static void	flush_frame(int full)
{
	int	row;

	row = 0;
	while (row < g_H && row < MAXROW)
	{
		if (full || strcmp(g_cur[row], g_prev[row]))
		{
			printf("\033[%d;1H%s\033[K", row + 1, g_cur[row]);
			memcpy(g_prev[row], g_cur[row], MAXLINE);
		}
		row++;
	}
	fflush(stdout);
}

/* --- terminal ---------------------------------------------------------------- */
static struct termios	g_old;
static int				g_raw;
static int				g_tty = -1;

static void	restore(void)
{
	child_kill();
	if (g_raw)
	{
		printf("\033[?25h\033[?1049l");
		fflush(stdout);
		tcsetattr(g_tty, TCSAFLUSH, &g_old);
		g_raw = 0;
	}
}

static void	on_sig(int s)
{
	if (s == SIGWINCH)
		g_winch = 1;
	else
		g_quit = 1;
}

static void	measure(void)
{
	struct winsize	ws;

	if (ioctl(1, TIOCGWINSZ, &ws) == 0 && ws.ws_col && ws.ws_row)
	{
		g_W = ws.ws_col;
		g_H = ws.ws_row;
	}
	g_winch = 0;
}

static void	move_sel(int k)
{
	int	cur;
	int	r;
	int	c;
	int	nr;
	int	nc;
	int	step;

	cur = g_sel >= 0 ? g_sel : (g_focus >= 0 ? g_focus : 0);
	if (g_matrix && g_fn[cur].row[0])
	{
		r = mat_row(g_fn[cur].row);
		c = mat_col(g_fn[cur].col);
		nr = r + (k == 'd') - (k == 'u');
		nc = c + (k == 'r') - (k == 'l');
		if (nr >= 0 && nr < g_nrows && nc >= 0 && nc < g_ncols && g_mat[nr][nc] >= 0)
			g_sel = g_mat[nr][nc];
		else
			g_sel = cur;
		return ;
	}
	step = (k == 'u') ? -g_gridcols : (k == 'd') ? g_gridcols : (k == 'l') ? -1 : 1;
	cur += step;
	g_sel = (cur >= 0 && cur < g_nfn) ? cur : (g_sel >= 0 ? g_sel : 0);
}

static void	key(int k)
{
	if (!g_nfn && k != 'q')
		return ;
	if (k == 'u' || k == 'd' || k == 'l' || k == 'r')
	{
		g_cscroll = 0;
		move_sel(k);
	}
	else if (k == 'P')
		g_cscroll -= 6;
	else if (k == 'N')
		g_cscroll += 6;
	else if (k == 27)
	{
		g_sel = -1;
		g_view = -1;
		g_detail = 0;
		g_cscroll = 0;
	}
	else if (k == 'c' || k == 9)
		g_view = (g_view == 1) ? 0 : 1;
	else if (k == 10 || k == 13)
		g_detail = !g_detail;
	else if (k == 'p')
		g_pause = !g_pause;
	else if (k == 'w')
	{
		g_watch = !g_watch;
		if (g_watch)
			watch_scan(1);
	}
	else if (k == 'r' + 1000)
		;
	else if (k == 'q')
		g_quit = 1;
}

static int	read_keys(void)
{
	char	b[16];
	ssize_t	n;
	ssize_t	i;

	n = read(g_tty, b, sizeof(b));
	if (n <= 0)
		return (0);
	i = 0;
	while (i < n)
	{
		if (b[i] == 27 && i + 3 < n && b[i + 1] == '[' && (b[i + 2] == '5' || b[i + 2] == '6') && b[i + 3] == '~')
		{
			key(b[i + 2] == '5' ? 'P' : 'N');
			i += 4;
			continue ;
		}
		if (b[i] == 27 && i + 2 < n && b[i + 1] == '[')
		{
			key(b[i + 2] == 'A' ? 'u' : b[i + 2] == 'B' ? 'd' : b[i + 2] == 'C' ? 'r' : b[i + 2] == 'D' ? 'l' : 0);
			i += 3;
			continue ;
		}
		if (b[i] == '[')
			key('P');
		else if (b[i] == ']')
			key('N');
		else if (b[i] == 'k')
			key('u');
		else if (b[i] == 'j')
			key('d');
		else if (b[i] == 'h')
			key('l');
		else if (b[i] == 'l')
			key('r');
		else if (b[i] == 'r')
		{
			/* relancer l'unite choisie (ou suivie) */
			int	d = g_sel >= 0 ? g_sel : g_focus;

			if (d >= 0)
				rerun(g_fn[d].name);
		}
		else
			key(b[i]);
		i++;
	}
	return (1);
}

/* --- main --------------------------------------------------------------------- */
int	main(int argc, char **argv)
{
	int			demo;
	const char	*dir;
	const char	*follow;
	const char	*replay;
	const char	*sel_name;
	double		speed;
	double		snap;
	int			i;
	struct pollfd	pf;

	demo = 0;
	dir = "libft/tests";
	follow = NULL;
	replay = NULL;
	sel_name = NULL;
	speed = 1.0;
	snap = -1;
	memset(g_mat, -1, sizeof(g_mat));
	i = 1;
	while (i < argc)
	{
		if (!strcmp(argv[i], "--demo"))
			demo = 1;
		else if (!strcmp(argv[i], "--follow") && i + 1 < argc)
			follow = argv[++i];
		else if (!strcmp(argv[i], "--replay") && i + 1 < argc)
			replay = argv[++i];
		else if (!strcmp(argv[i], "--rerun") && i + 1 < argc)
			g_rerun = argv[++i];
		else if (!strcmp(argv[i], "--speed") && i + 1 < argc)
			speed = atof(argv[++i]);
		else if (!strcmp(argv[i], "--project") && i + 1 < argc)
			cpy(g_projdir, sizeof(g_projdir), argv[++i]);
		else if (!strcmp(argv[i], "--project-name") && i + 1 < argc)
			i++;
		else if (!strcmp(argv[i], "--select") && i + 1 < argc)
			sel_name = argv[++i];
		else if (!strcmp(argv[i], "--view") && i + 1 < argc)
			g_view = atoi(argv[++i]);
		else if (!strcmp(argv[i], "--scroll") && i + 1 < argc)
			g_cscroll = atoi(argv[++i]);
		else if (!strcmp(argv[i], "--snapshot") && i + 1 < argc)
			snap = atof(argv[++i]);
		else if (!strcmp(argv[i], "--size") && i + 1 < argc)
		{
			sscanf(argv[++i], "%dx%d", &g_W, &g_H);
			g_winch = 0;
		}
		else if (argv[i][0] != '-')
			dir = argv[i];
		i++;
	}
	if (!demo && !follow && !replay)
	{
		fprintf(stderr, "usage : b42ui --follow EVENTS [--rerun CMD] | --replay EVENTS | --demo\n");
		return (2);
	}
	if (replay)
	{
		/* une image de l'etat final d'un fichier d'evenements, sans terminal */
		FILE	*f;
		char	line[MAXLINE];

		f = fopen(replay, "r");
		if (!f)
		{
			fprintf(stderr, "b42ui : %s illisible\n", replay);
			return (2);
		}
		g_virtual = 1000;
		g_t0 = 0;
		while (fgets(line, sizeof(line), f))
			handle_line(line, 0);
		fclose(f);
		g_virtual = 1002;
		if (sel_name)
			g_sel = fn_find(sel_name);
		render();
		i = 0;
		while (i < g_H && i < MAXROW)
			printf("%s\n", g_cur[i++]);
		return (0);
	}
	if (snap >= 0)
	{
		double	t;

		g_virtual = 0;
		g_t0 = 0;
		g_demo = 1;
		demo_init(dir, speed);
		t = 0;
		while (t < snap)
		{
			t += 0.033;
			g_virtual = t;
			demo_tick();
		}
		if (sel_name)
			g_sel = fn_find(sel_name);
		render();
		i = 0;
		while (i < g_H && i < MAXROW)
			printf("%s\n", g_cur[i++]);
		return (0);
	}
	g_tty = open("/dev/tty", O_RDWR);
	if (g_tty < 0)
	{
		fprintf(stderr, "b42ui : pas de terminal\n");
		return (2);
	}
	tcgetattr(g_tty, &g_old);
	{
		struct termios	raw = g_old;

		raw.c_lflag &= ~(ICANON | ECHO);
		raw.c_cc[VMIN] = 0;
		raw.c_cc[VTIME] = 0;
		tcsetattr(g_tty, TCSAFLUSH, &raw);
	}
	g_raw = 1;
	atexit(restore);
	signal(SIGINT, on_sig);
	signal(SIGTERM, on_sig);
	signal(SIGWINCH, on_sig);
	printf("\033[?1049h\033[?25l\033[2J");
	g_t0 = now();
	g_demo = demo;
	if (follow)
	{
		cpy(g_tail[0].path, sizeof(g_tail[0].path), follow);
		g_tail[0].src = 0;
	}
	if (demo)
		demo_init(dir, speed);
	while (!g_quit)
	{
		if (g_winch)
		{
			measure();
			memset(g_prev, 0, sizeof(g_prev));
			printf("\033[2J");
		}
		pf.fd = g_tty;
		pf.events = POLLIN;
		if (poll(&pf, 1, 33) > 0 && (pf.revents & POLLIN))
			read_keys();
		if (demo && !g_pause)
			demo_tick();
		if (follow && !g_pause)
			tail_poll(&g_tail[0]);
		child_poll();
		if (g_watch && !g_demo && g_projdir[0] && now() >= g_wnext)
		{
			g_wnext = now() + 0.5;
			if (g_child <= 0)
				watch_scan(0);
		}
		render();
		flush_frame(0);
	}
	restore();
	return (0);
}
