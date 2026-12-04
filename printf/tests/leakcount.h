/* ************************************************************************** */
/*  leakcount.h : detection des fuites sur macOS (ou LeakSanitizer n'existe pas)  */
/*                                                                            */
/*  Inclus par tester.h seulement sur Apple. Les .c sont compiles avec           */
/*  -Dmalloc=__wrap_malloc -Dfree=__wrap_free : __wrap_malloc note chaque bloc, */
/*  __wrap_free l'oublie. A la fin du test, un bloc jamais libere est une fuite  */
/*  sauf s'il est encore ATTEIGNABLE depuis les variables globales / static     */
/*  (comme LeakSanitizer : le "stash" d'un get_next_line n'est pas une fuite).   */
/*  Les blocs qui ne viennent pas de malloc (strdup de la libc...) ne sont pas  */
/*  suivis, leur free est ignore.                                               */
/* ************************************************************************** */

#ifndef LEAKCOUNT_H
# define LEAKCOUNT_H

# include <dlfcn.h>
# include <mach-o/dyld.h>
# include <mach-o/getsect.h>
# include <stdint.h>
# include <stdio.h>
# include <string.h>

# define LIVE_SLOTS 65536
# define LIVE_TOMB ((void *)1)

void			__real_free(void *ptr);

static void		*g_live[LIVE_SLOTS];
static size_t	g_live_size[LIVE_SLOTS];
static void		*g_live_from[LIVE_SLOTS];
static char		g_live_mark[LIVE_SLOTS];
static int		g_live_todo[LIVE_SLOTS];

static size_t	live_next(size_t i)
{
	return ((i + 1) & (LIVE_SLOTS - 1));
}

static size_t	live_hash(const void *p)
{
	return (((uintptr_t)p >> 4) & (LIVE_SLOTS - 1));
}

static void	leak_track(void *p, size_t size, void *from)
{
	size_t	i;
	size_t	n;

	if (p == NULL)
		return ;
	i = live_hash(p);
	n = 0;
	while (n++ < LIVE_SLOTS)
	{
		if (g_live[i] == NULL || g_live[i] == LIVE_TOMB)
		{
			g_live[i] = p;
			g_live_size[i] = size;
			g_live_from[i] = from;
			return ;
		}
		i = live_next(i);
	}
}

static long	live_find(const void *p)
{
	size_t	i;
	size_t	n;

	if ((uintptr_t)p < 4096)
		return (-1);
	i = live_hash(p);
	n = 0;
	while (n++ < LIVE_SLOTS && g_live[i] != NULL)
	{
		if (g_live[i] == p)
			return ((long)i);
		i = live_next(i);
	}
	return (-1);
}

void	__wrap_free(void *ptr)
{
	long	i;

	if (ptr != NULL)
	{
		i = live_find(ptr);
		if (i >= 0)
			g_live[i] = LIVE_TOMB;
	}
	__real_free(ptr);
}

/* mots de [lo, hi[ qui sont l'adresse d'un bloc vivant : marque et empile.
** Pas d'instrumentation ASan : on lit des zones qu'ASan considere interdites (redzones des globales). */
__attribute__((no_sanitize("address")))
static void	leak_scan(const char *lo, const char *hi, int *todo_n)
{
	const uintptr_t	*w;
	long			i;
	uintptr_t		a;

	w = (const uintptr_t *)(((uintptr_t)lo + 7) & ~(uintptr_t)7);
	while ((const char *)(w + 1) <= hi)
	{
		a = (uintptr_t)w;
		/* pas nos propres tableaux : ils contiennent tous les pointeurs */
		if ((a >= (uintptr_t)g_live && a < (uintptr_t)(g_live + LIVE_SLOTS))
			|| (a >= (uintptr_t)g_live_from
				&& a < (uintptr_t)(g_live_from + LIVE_SLOTS))
			|| (a >= (uintptr_t)g_live_todo
				&& a < (uintptr_t)(g_live_todo + LIVE_SLOTS)))
		{
			w++;
			continue ;
		}
		i = live_find((const void *)*w);
		if (i >= 0 && !g_live_mark[i])
		{
			g_live_mark[i] = 1;
			g_live_todo[(*todo_n)++] = (int)i;
		}
		w++;
	}
}

/* nombre de blocs jamais liberes et inatteignables ; *from = qui a alloue le 1er */
static int	live_count(void **from)
{
	const struct segment_command_64	*seg;
	const char						*lo;
	int								todo_n;
	int								i;
	int								n;

	memset(g_live_mark, 0, sizeof(g_live_mark));
	todo_n = 0;
	seg = getsegbyname("__DATA");
	if (seg != NULL)
	{
		lo = (const char *)(seg->vmaddr + (uintptr_t)_dyld_get_image_vmaddr_slide(0));
		leak_scan(lo, lo + seg->vmsize, &todo_n);
	}
	while (todo_n > 0)
	{
		i = g_live_todo[--todo_n];
		leak_scan((const char *)g_live[i], (const char *)g_live[i]
			+ g_live_size[i], &todo_n);
	}
	n = 0;
	i = 0;
	while (i < LIVE_SLOTS)
	{
		if (g_live[i] != NULL && g_live[i] != LIVE_TOMB && !g_live_mark[i])
		{
			if (n++ == 0)
				*from = g_live_from[i];
		}
		i++;
	}
	return (n);
}

/* 1 si des blocs de malloc sont perdus (affiche pourquoi) */
static int	leak_report(void)
{
	void	*from;
	Dl_info	dl;
	int		n;

	from = NULL;
	n = live_count(&from);
	if (n == 0)
		return (0);
	fprintf(stderr, "  fuite    : %d bloc(s) alloue(s) avec malloc, jamais "
		"libere(s) et plus atteignables\n", n);
	if (dladdr(from, &dl) && dl.dli_sname != NULL)
		fprintf(stderr, "             par exemple alloue dans %s\n",
			dl.dli_sname);
	return (1);
}

#endif
