#!/bin/sh
# run_tests.sh : verifie ta libft (fichiers, prototypes), la compile avec les sanitizers, puis lance les tests.
#
#   ./run_tests.sh                  tout
#   ./run_tests.sh strlen split     seulement ft_strlen et ft_split
#   ./run_tests.sh -v [...]         detaille : ce que chaque test verifie, plus d'erreurs et de trace par fonction
#   ./run_tests.sh --null [...]     idem avec des NULL en parametre (parties 2 et 3)
#   LIBFT=/chemin/libft ./run_tests.sh   par defaut : le dossier d'ou tu lances le script
#
# Etapes :
#   1. fichiers : libft.h, Makefile, ft_*.c bien nommes (casse comprise : un Ft_split.c passe sur Mac et casse sur Linux)
#   2. libft.h : compile seul, garde d'inclusion, prototypes comparables a ceux du sujet
#   3. tes ft_*.c sont recompiles ici (build/) avec -Wall -Wextra -Werror et -fsanitize=address,undefined
#   4. un test par fonction : pas codee, ne compile pas, prototype faux, depend d'une fonction pas codee, OK ou KO
# (sans libubsan, comme sur les PC de 42 : address seul, avec un avertissement)

usage() {
	sed -n '2,15p' "$0" | sed 's/^# \{0,1\}//'
}

VERBOSE=0
NULLMODE=0
wanted=""
for a in "$@"; do
	case "$a" in
	-v | --verbose) VERBOSE=1 ;;
	--null) NULLMODE=1 ;;
	-h | --help)
		usage
		exit 0
		;;
	-*)
		echo "option inconnue : $a (voir --help)"
		exit 2
		;;
	*)
		w="${a#ft_}"
		wanted="$wanted ${w%.c}"
		;;
	esac
done

LIBFT_IN="${LIBFT:-$PWD}" # par defaut : le dossier d'ou tu lances le script (ta libft)
LIBFT="$(cd "$LIBFT_IN" 2>/dev/null && pwd)"
BUILD="build"
TIMEOUT=5
if [ "$VERBOSE" = 1 ]; then
	MAX_SHOWN=8 # erreurs detaillees par fonction
	MAX_FUNCS=999 # fonctions KO detaillees (les suivantes : une ligne)
	MAX_SAN=40 # lignes de trace sanitizer par fonction
else
	MAX_SHOWN=3
	MAX_FUNCS=6
	MAX_SAN=14
fi
export B42_MAX_SHOWN="$MAX_SHOWN"

# les fonctions, dans l'ordre du sujet
PART1="isalpha isdigit isalnum isascii isprint strlen memset bzero memcpy
memmove strlcpy strlcat toupper tolower strchr strrchr strncmp memchr memcmp
strnstr atoi calloc strdup"
PART2="substr strjoin strtrim split itoa strmapi striteri putchar_fd
putstr_fd putendl_fd putnbr_fd"
PART3="lstnew lstadd_front lstsize lstlast lstadd_back lstdelone lstclear
lstiter lstmap"
ALL="$PART1 $PART2 $PART3"

# prototypes du sujet (v1.3) : nom|type de retour|types des parametres
PROTOS='isalpha|int|int
isdigit|int|int
isalnum|int|int
isascii|int|int
isprint|int|int
strlen|size_t|const char *
memset|void *|void *, int, size_t
bzero|void|void *, size_t
memcpy|void *|void *, const void *, size_t
memmove|void *|void *, const void *, size_t
strlcpy|size_t|char *, const char *, size_t
strlcat|size_t|char *, const char *, size_t
toupper|int|int
tolower|int|int
strchr|char *|const char *, int
strrchr|char *|const char *, int
strncmp|int|const char *, const char *, size_t
memchr|void *|const void *, int, size_t
memcmp|int|const void *, const void *, size_t
strnstr|char *|const char *, const char *, size_t
atoi|int|const char *
calloc|void *|size_t, size_t
strdup|char *|const char *
substr|char *|char const *, unsigned int, size_t
strjoin|char *|char const *, char const *
strtrim|char *|char const *, char const *
split|char **|char const *, char
itoa|char *|int
strmapi|char *|char const *, char (*)(unsigned int, char)
striteri|void|char *, void (*)(unsigned int, char *)
putchar_fd|void|char, int
putstr_fd|void|char *, int
putendl_fd|void|char *, int
putnbr_fd|void|int, int
lstnew|t_list *|void *
lstadd_front|void|t_list **, t_list *
lstsize|unsigned int|t_list *
lstlast|t_list *|t_list *
lstadd_back|void|t_list **, t_list *
lstdelone|void|t_list *, void (*)(void *)
lstclear|void|t_list **, void (*)(void *)
lstiter|void|t_list *, void (*)(void *)
lstmap|t_list *|t_list *, void *(*)(void *), void (*)(void *)'

GREEN="\033[32m"
RED="\033[31m"
YELLOW="\033[33m"
DIM="\033[2m"
RESET="\033[0m"

# Sanitizers : seulement ceux que cette machine sait lier et lancer. Sur les PC de 42 libubsan manque, donc
# -fsanitize=undefined ne se lie pas : on retombe sur address seul (puis sur rien), avec un avertissement.
san_ok() {
	probe="$(mktemp)" || return 1
	printf 'int main(void){return 0;}\n' | cc -x c -fsanitize="$1" -o "$probe" - 2>/dev/null && "$probe" >/dev/null 2>&1
	rc=$?
	rm -f "$probe"
	return $rc
}
if san_ok address,undefined; then
	KINDS="address,undefined"
elif san_ok address; then
	KINDS="address"
	printf "${YELLOW}UBSan indisponible ici (libubsan manquante) : seulement ASan, les comportements indefinis ne sont pas detectes${RESET}\n"
else
	KINDS=""
	printf "${YELLOW}ASan/UBSan indisponibles ici : tests sans sanitizer, erreurs memoire et comportements indefinis non detectes${RESET}\n"
fi
SAN="-g"
[ -n "$KINDS" ] && SAN="$SAN -fsanitize=$KINDS -fno-sanitize=signed-integer-overflow -fno-sanitize-recover=all"
export ASAN_OPTIONS="allocator_may_return_null=1:max_malloc_fill_size=1048576:exitcode=42:abort_on_error=0"
export LSAN_OPTIONS="exitcode=42"
export UBSAN_OPTIONS="print_stacktrace=1:exitcode=42"

# Portabilite : Linux (GNU ld) et macOS (ld64 : pas de --wrap, pas de libbsd, symboles prefixes par _, parfois pas de timeout)
OS="$(uname -s)"
if [ "$OS" = "Darwin" ]; then
	SYM="_"
	# pas de --wrap : on renomme malloc/free en __wrap_malloc/__wrap_free dans les .c compiles ici (libft et tests) ; __real_malloc/__real_free
	# viennent de tests/real_malloc.c. Les wrappers comptent aussi les blocs jamais liberes : ASan ne detecte pas les fuites sur Mac.
	WRAP="-Dmalloc=__wrap_malloc -Dfree=__wrap_free"
	WRAPLD="$BUILD/real_malloc.o"
	LIBBSD=""
else
	SYM=""
	WRAP=""
	WRAPLD="-Wl,--wrap=malloc"
	LIBBSD="-lbsd"
fi

# Outils de la machine : nm lit-il les objets d'ici ? libbsd est-elle installee ? Sans nm, aucune fonction ne serait reconnue (« pas codee »
# partout) : on le dit et on se fie alors aux noms de fichiers. Sans libbsd, strlcpy / strlcat / strnstr de reference viennent de tests/bsd_ref.c.
NM_OK=0
BSD_OK=1
probe="$(mktemp -d)" && {
	printf 'int b42_probe(void){return 0;}\n' >"$probe/p.c"
	if cc -c "$probe/p.c" -o "$probe/p.o" 2>/dev/null && nm "$probe/p.o" 2>/dev/null | awk '$2 == "T" { print $3 }' | grep -qx "${SYM}b42_probe"; then
		NM_OK=1
	fi
	if [ "$OS" != "Darwin" ]; then
		BSD_OK=0
		printf '#include <bsd/string.h>\nint main(void){char b[2];return (int)strlcpy(b, "", 2);}\n' >"$probe/b.c"
		if cc "$probe/b.c" -lbsd -o "$probe/b" 2>/dev/null && "$probe/b"; then BSD_OK=1; fi
	fi
	rm -rf "$probe"
}
if [ "$NM_OK" = 0 ]; then
	printf "${YELLOW}nm ne lit pas les objets sur cette machine (nm : %s) : les fonctions sont reconnues d'apres les noms de fichiers ft_*.c${RESET}\n" "$(command -v nm || echo absent)"
fi
if [ "$BSD_OK" = 0 ]; then
	LIBBSD="-DB42_NO_BSD tests/bsd_ref.c"
	printf "${YELLOW}libbsd absente ici : strlcpy, strlcat et strnstr de reference viennent de tests/bsd_ref.c${RESET}\n"
fi
if command -v timeout >/dev/null 2>&1; then
	run_timeout() { timeout "$@"; }
elif command -v gtimeout >/dev/null 2>&1; then
	run_timeout() { gtimeout "$@"; }
else
	# macOS ancien sans timeout : perl est toujours la ; SIGALRM -> code 124 comme timeout
	run_timeout() {
		perl -e '$s = shift; $p = fork(); if (!$p) { exec @ARGV or exit 127 } $SIG{ALRM} = sub { kill 9, $p; waitpid $p, 0; exit 124 }; alarm $s; waitpid $p, 0; exit($? & 127 ? 128 + ($? & 127) : $? >> 8)' "$@"
	}
fi

# nombre de compilations / tests lances en meme temps
JOBS="$( (nproc || sysctl -n hw.ncpu || echo 4) 2>/dev/null | head -n 1)"
case "$JOBS" in '' | *[!0-9]* | 0) JOBS=4 ;; esac

cd "$(dirname "$0")" || exit 1
if [ -z "$LIBFT" ] || [ ! -f "$LIBFT/libft.h" ]; then
	printf "${RED}libft.h introuvable dans %s${RESET} (LIBFT=chemin)\n" "$LIBFT_IN"
	exit 1
fi

# ---- petits outils ---------------------------------------------------------------

# enleve le chemin de la libft des messages
short() {
	awk -v p="$LIBFT/" '{ while ((i = index($0, p)) > 0) $0 = substr($0, 1, i - 1) substr($0, i + length(p)); print }'
}

# show_errors <fichier> <max> : les lignes "error" d'une sortie de compilateur, indentees
show_errors() {
	total=$(grep -c 'error:\|\*\*\*\|Error [0-9]' "$1")
	if [ "$total" -gt 0 ]; then
		grep 'error:\|\*\*\*\|Error [0-9]' "$1" | short | head -n "$2" | sed 's/^/        /'
		[ "$total" -gt "$2" ] && printf '        ... et %d erreur(s) de plus\n' $((total - $2))
	else
		short <"$1" | head -n 5 | sed 's/^/        /'
	fi
}

# is_libft_fn <ft_xxx> : une des 43 fonctions du sujet ?
is_libft_fn() {
	for n in $ALL; do [ "$1" = "ft_$n" ] && return 0; done
	return 1
}

# proto_of <nom> : remplit p_ret et p_params avec le prototype du sujet
proto_of() {
	line=$(printf '%s\n' "$PROTOS" | grep "^$1|")
	IFS='|' read -r _n p_ret p_params <<EOF
$line
EOF
	case "$p_ret" in
	*'*') p_sig="${p_ret}ft_$1($p_params)" ;;
	*) p_sig="$p_ret ft_$1($p_params)" ;;
	esac
}

# found_proto <nom> : le prototype ecrit dans libft.h (vide si la fonction n'y est pas declaree)
# build/found.txt (nom<TAB>prototype) est fait une fois par index_header
index_header() {
	grep -v '^[[:space:]]*\(/\*\|\*\|#\)' "$LIBFT/libft.h" | awk 'BEGIN { RS = ";" }
		!/{/ && match($0, /ft_[a-z_0-9]+[ \t]*\(/) {
			n = substr($0, RSTART, RLENGTH); sub(/[ \t]*\($/, "", n); sub(/^ft_/, "", n)
			d = $0; gsub(/[ \t\n]+/, " ", d); sub(/^ /, "", d); sub(/ \(/, "(", d); gsub(/\( /, "(", d)
			if (!(n in seen)) { seen[n] = 1; print n "\t" d ";" }
		}' >"$BUILD/found.txt"
}
found_proto() {
	awk -F'\t' -v n="$1" '$1 == n { print $2; exit }' "$BUILD/found.txt"
}

# describe <test.c> : la 1re ligne (ce que fait le test) ; avec -v aussi un point par groupe de verifications
describe() {
	awk -v v="$VERBOSE" '
		function clean(l) { sub(/^[ \t]*\/\* */, "", l); sub(/ *\*\/[ \t]*$/, "", l); return l }
		NR == 1 { print clean($0); next }
		v == 1 && /^[ \t]+\/\* .* \*\/[ \t]*$/ { n++; if (n <= 14) print "- " clean($0) }
		END { if (v == 1 && n > 14) print "- ... (" n - 14 " autres groupes dans " FILENAME ")" }' "$1"
}

# decorate <sortie du test> <test.c> : met en forme ce que le test a ecrit sur stderr
# - verifications KO : la ligne du CHECK, le groupe du test ou elle se trouve, obtenu/attendu
# - sanitizer : le type d'erreur et les lignes de TON code (pas les 40 lignes de trace brute)
decorate() {
	awk -v testc="$2" -v maxsan="$MAX_SAN" -v lib="$LIBFT" '
	function base(p) { sub(/^.*\//, "", p); return p }
	function section(ln,   i) {
		for (i = ln; i >= 1; i--) if (i in cm) return cm[i]
		return ""
	}
	function emit(l) { if (nsan < maxsan) print l; else cut++; nsan++ }
	BEGIN {
		while ((getline l < testc) > 0) {
			n++; src[n] = l
			if (l ~ /^[ \t]+\/\* .* \*\/[ \t]*$/) { c = l; sub(/^[ \t]*\/\* */, "", c); sub(/ *\*\/[ \t]*$/, "", c); cm[n] = c }
		}
	}
	/^  .*KO.* [^ ]+\.c:[0-9]+ / {
		print; shown++
		if (match($0, /[A-Za-z0-9_.\/]+\.c:[0-9]+/)) {
			loc = substr($0, RSTART, RLENGTH); sub(/^.*:/, "", loc)
			s = section(loc + 0); if (s != "") print "       groupe   : " s
		}
		inko = 1; next
	}
	inko && /^       / { print; next }
	/^  \.\.\. et / { print; next }
	/^  fuite / || /^             / { print; next }
	{ inko = 0 }
	/ERROR: (Address|Leak)Sanitizer/ {
		t = $0; sub(/^.*ERROR: /, "", t); sub(/ on (unknown )?address.*$/, "", t); sub(/ \(pc .*$/, "", t)
		emit("sanitizer : " t); frames = 0; testframe = 0
		if (t ~ /Leak/) emit("            (chaque malloc doit avoir son free, aussi quand un malloc echoue ; bloc cree par le test : ta fonction devait-elle le liberer ?)")
		next
	}
	/runtime error:/ {
		if (match($0, /[^ \/]+\.c:[0-9]+:[0-9]+: runtime error: .*/)) emit("sanitizer : " substr($0, RSTART, RLENGTH))
		frames = 0; testframe = 0; next
	}
	/(allocated by thread|freed by thread)/ {
		t = ($0 ~ /freed by/) ? "libere par :" : "alloue par :"
		emit("            " t); frames = 0; testframe = 0; next
	}
	/^[ \t]*(READ|WRITE) of size/ { t = $0; sub(/^[ \t]*/, "", t); sub(/ at 0x.*$/, "", t); emit("            " t); next }
	/(Direct|Indirect) leak of/ { t = $0; sub(/^[ \t]*/, "", t); sub(/ allocated from:.*$/, "", t); if (++leaks <= 3) emit("            " t); frames = 0; next }
	/^[ \t]*#[0-9]+ 0x[0-9a-f]+ in / {
		t = $0; sub(/^[ \t]*#[0-9]+ 0x[0-9a-f]+ in /, "", t)
		fn = t; sub(/ .*$/, "", fn)
		loc = t; sub(/^[^ ]+ /, "", loc); if (loc ~ /:[0-9]+:[0-9]+$/) sub(/:[0-9]+$/, "", loc); loc = base(loc)
		if (loc ~ /^ft_.*\.c:[0-9]+/) {
			if (frames++ < 4) emit("              dans " fn "  (" loc ")")
		} else if (loc ~ /^test_ft_.*\.c:[0-9]+/ && !testframe) {
			testframe = 1
			ln = loc; sub(/^.*:/, "", ln); code = src[ln + 0]; sub(/^[ \t]*/, "", code)
			emit("              appele par " loc ((ln + 0) in src ? "  " code : ""))
		}
		next
	}
	/^[ \t]*(SUMMARY|AddressSanitizer can not)/ { if (nsan == 0) emit("sanitizer : " $0); next }
	END {
		if (cut > 0) print "        (... " cut " lignes de trace de plus : -v)"
	}' "$1"
}


# project_check : Makefile et depot, d'apres le sujet (rules, pas de relink, ar, flags, pas de global, fichiers du depot, README)
# Tout se passe dans une copie (build/proj) : ton dossier n'est pas touche.
project_check() {
	P="$BUILD/proj"
	: >"$BUILD/proj.txt"
	rm -rf "$P"
	mkdir -p "$P"
	(cd "$LIBFT" && tar cf - --exclude=.git --exclude='*.o' --exclude='*.a' --exclude=a.out .) | (cd "$P" && tar xf -)
	pk() { printf '%s\n' "$1" >>"$BUILD/proj.txt"; }
	mk() { make -C "$P" "$@" >"$BUILD/mk.txt" 2>&1; }
	if [ ! -f "$P/Makefile" ]; then
		return
	fi
	grep -Eq '^NAME[[:space:]]*[:?+]?=' "$P/Makefile" || pk "Makefile : variable NAME absente"
	grep -Eq '^\$\((NAME)\)[[:space:]]*:' "$P/Makefile" || pk "Makefile : regle \$(NAME) absente"
	for r in all clean fclean re; do
		grep -Eq "^$r[[:space:]]*:" "$P/Makefile" || pk "Makefile : regle $r absente (obligatoire : \$(NAME), all, clean, fclean, re)"
	done
	grep -q 'libtool' "$P/Makefile" && pk "Makefile : libtool est interdit, utilise ar"
	grep -q 'std=c99' "$P/Makefile" && pk "Makefile : -std=c99 est interdit (restrict ne doit pas etre utilise)"
	grep -v '^[[:space:]]*\(/\*\|\*\)' "$LIBFT/libft.h" | grep -qw restrict && pk "libft.h : le mot-cle restrict est interdit dans tes prototypes"
	# depot : fichiers inutiles (interdits) et tout a la racine
	if git -C "$LIBFT" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
		extra=$(git -C "$LIBFT" ls-files . | grep -v -E '^(Makefile|libft\.h|ft_[a-z_0-9]+\.c|README\.md|\.gitignore)$' | tr '\n' ' ')
		[ -z "$extra" ] || pk "fichiers versionnes qui ne devraient pas l'etre (fichier inutile = interdit) : $extra"
	fi
	# README : 1re ligne en italique + sections
	if [ ! -f "$LIBFT/README.md" ]; then
		pk "README.md absent (obligatoire a la racine)"
	else
		first=$(head -n 1 "$LIBFT/README.md")
		case "$first" in
		'*This activity has been created as part of the 42 curriculum by '*'*' | '_This activity has been created as part of the 42 curriculum by '*'_') ;;
		*) pk "README.md : la 1re ligne doit etre en italique : *This activity has been created as part of the 42 curriculum by <login>.*" ;;
		esac
		for sec in Description Instructions Resources; do
			grep -Eqi "^#+[[:space:]]*$sec" "$LIBFT/README.md" || pk "README.md : section \"$sec\" absente"
		done
	fi
	# variables globales (symboles de donnees exportes) : interdit. Compilation a part, sans sanitizer (ASan ajoute ses propres symboles)
	mkdir -p "$BUILD/g"
	(cd "$BUILD/g" && cc -c "$LIBFT"/ft_*.c >/dev/null 2>&1)
	globals=$(nm "$BUILD"/g/*.o 2>/dev/null | awk '$2 ~ /^[BDCS]$/ { sub(/^_/, "", $3); printf "%s ", $3 }')
	[ -z "$globals" ] || pk "variable globale interdite : $globals(static dans la fonction si besoin)"
	if ! mk; then
		pk "make : echec de la compilation"
		show_errors "$BUILD/mk.txt" 3 >>"$BUILD/proj.txt"
		return
	fi
	[ -f "$P/libft.a" ] || pk "make ne cree pas libft.a a la racine du depot"
	grep -Eq '(^|[[:space:]@])ar[[:space:]]' "$P/Makefile" || pk "Makefile : la bibliotheque doit etre creee avec la commande ar"
	# pas de relink : un 2e make sans rien changer ne doit rien lancer (make -n : affiche sans executer)
	make -C "$P" -n >"$BUILD/mkr.txt" 2>&1
	if grep -Eq '(^|[[:space:]/])(cc|gcc|clang|ar)[[:space:]]' "$BUILD/mkr.txt"; then
		pk "Makefile : relink ! un 2e make sans rien changer recompile ou refait libft.a"
	fi
	# flags et compilateur : ce que make lancerait depuis zero (-B : tout reconstruire)
	make -C "$P" -n -B >"$BUILD/mkn.txt" 2>&1
	if ! grep -Eq '(^|[[:space:]/])cc[[:space:]]' "$BUILD/mkn.txt"; then
		pk "Makefile : le sujet impose le compilateur cc (gcc / clang ecrits en dur ?)"
	fi
	for f in -Wall -Wextra -Werror; do
		grep -q -- "$f" "$BUILD/mkn.txt" || pk "Makefile : le flag $f n'est pas passe a la compilation"
	done
	# clean / fclean / re
	mk clean
	if [ -n "$(find "$P" -name '*.o' 2>/dev/null | head -n 1)" ]; then pk "make clean : des .o restent"; fi
	[ -f "$P/libft.a" ] || pk "make clean : ne doit pas supprimer libft.a (c'est le role de fclean)"
	mk fclean
	[ -f "$P/libft.a" ] && pk "make fclean : libft.a n'est pas supprimee"
	# re : le build complet vient d'etre fait ; on verifie que re supprime puis reconstruit, sans recompiler une 2e fois
	make -C "$P" -n re >"$BUILD/mkre.txt" 2>&1
	if ! grep -Eq '(^|[[:space:]/])ar[[:space:]]' "$BUILD/mkre.txt" || ! grep -Eq '(^|[[:space:]/])(cc|gcc|clang)[[:space:]]' "$BUILD/mkre.txt"; then
		pk "make re : ne reconstruit pas la bibliotheque (fclean puis all ?)"
	fi
}

# project_report : attend project_check (lance en parallele) et affiche son resultat
project_report() {
	wait "$PROJ_PID"
	if [ -s "$BUILD/proj.txt" ]; then
		while IFS= read -r l; do
			case "$l" in
			"        "*) printf '%s\n' "$l" ;;
			*) pre_ko "$l" ;;
			esac
		done <"$BUILD/proj.txt"
	else
		printf "${GREEN}[ OK ]${RESET} Makefile et depot : regles, pas de relink, cc -Wall -Wextra -Werror, ar, pas de globale, README\n"
	fi
}


# ---- 1. fichiers : noms exacts (casse comprise), libft.h, Makefile --------------------
pre=0
pre_ko() {
	printf "${RED}[ !! ]${RESET} %s\n" "$1"
	pre=$((pre + 1))
}
rm -rf "$BUILD"
mkdir -p "$BUILD/obj" "$BUILD/err" "$BUILD/sym"
ls -1A "$LIBFT" >"$BUILD/dir.txt"
index_header
TESTDIR="tests"
[ "$NULLMODE" = 1 ] && TESTDIR="tests/null"

printf "libft_test  %s  ${DIM}(sanitizers : %s)${RESET}\n" "$LIBFT" "${KINDS:-aucun}"
if [ "$NULLMODE" = 0 ]; then
	{
		echo libft.h
		echo Makefile
		for n in $ALL; do echo "ft_$n.c"; done
	} >"$BUILD/expected.txt"
	awk '
	function lev(a, b,   i, j, la, lb, c, m) {
		la = length(a); lb = length(b)
		for (i = 0; i <= la; i++) d[i, 0] = i
		for (j = 0; j <= lb; j++) d[0, j] = j
		for (i = 1; i <= la; i++) for (j = 1; j <= lb; j++) {
			c = (substr(a, i, 1) == substr(b, j, 1)) ? 0 : 1
			m = d[i - 1, j] + 1
			if (d[i, j - 1] + 1 < m) m = d[i, j - 1] + 1
			if (d[i - 1, j - 1] + c < m) m = d[i - 1, j - 1] + c
			d[i, j] = m
		}
		return d[la, lb]
	}
	function norm(f) { f = tolower(f); sub(/\.[^.]*$/, "", f); gsub(/_/, "", f); return f }
	FNR == NR { ne++; expd[ne] = $0; isexp[$0] = 1; next }
	{ nd++; ent[nd] = $0; have[$0] = 1; low[tolower($0)] = $0 }
	END {
		for (i = 1; i <= ne; i++) {
			e = expd[i]
			if (e in have) continue
			if (tolower(e) in low) { print "CASE\t" low[tolower(e)] "\t" e; fixed[low[tolower(e)]] = 1; continue }
			missing[++nm] = e
			if (e == "libft.h" || e == "Makefile") print "MISSING\t" e
		}
		for (k = 1; k <= nd; k++) {
			f = ent[k]
			if (f in isexp || f in fixed) continue
			if (f !~ /\.(c|C|cc|cpp)$/) continue
			best = ""; bd = 99
			for (i = 1; i <= nm; i++) {
				e = missing[i]
				if (e !~ /^ft_/) continue
				dd = lev(norm(f), norm(e))
				if (dd < bd) { bd = dd; best = e }
			}
			if (best != "" && bd <= 2) print "SIMILAR\t" f "\t" best
		}
	}' "$BUILD/expected.txt" "$BUILD/dir.txt" >"$BUILD/names.txt"
	while IFS="$(printf '\t')" read -r kind a b; do
		case "$kind" in
		MISSING) pre_ko "$a : absent de $LIBFT" ;;
		CASE) pre_ko "$a : mauvaise casse, doit s'appeler $b (marche sur Mac, casse sur Linux / PC de 42)" ;;
		SIMILAR) pre_ko "$a : ressemble a $b (absent) : mauvais nom de fichier ?" ;;
		esac
	done <"$BUILD/names.txt"

	# ---- 2. libft.h : compile seul, garde d'inclusion --------------------------------
	hdr_ok=1
	printf '#include "libft.h"\nint main(void) { return 0; }\n' >"$BUILD/hdr1.c"
	printf '#include "libft.h"\n#include "libft.h"\nint main(void) { return 0; }\n' >"$BUILD/hdr2.c"
	if ! cc -fsyntax-only -I"$LIBFT" "$BUILD/hdr1.c" 2>"$BUILD/err/hdr1.txt"; then
		hdr_ok=0
		pre_ko "libft.h : ne compile pas tout seul (il doit inclure ce dont il a besoin : stddef.h pour size_t...)"
		show_errors "$BUILD/err/hdr1.txt" 3
	elif ! cc -fsyntax-only -I"$LIBFT" "$BUILD/hdr2.c" 2>"$BUILD/err/hdr2.txt"; then
		pre_ko "libft.h : inclus 2 fois il ne compile plus (garde d'inclusion #ifndef LIBFT_H / #define / #endif manquante)"
		show_errors "$BUILD/err/hdr2.txt" 2
	fi

	# prototypes : declares dans libft.h ? comparables a ceux du sujet ?
	: >"$BUILD/declared.txt"
	: >"$BUILD/proto_bad.txt"
	if [ "$hdr_ok" = 1 ]; then
		{
			printf '#include "libft.h"\n#include <stdio.h>\nint main(void)\n{\n'
			for n in $ALL; do
				[ -n "$(found_proto "$n")" ] || continue
				echo "$n" >>"$BUILD/declared.txt"
				proto_of "$n"
				printf '\tif (!__builtin_types_compatible_p(__typeof__(ft_%s), %s(%s)))\n\t\tputs("%s");\n' "$n" "$p_ret" "$p_params" "$n"
			done
			printf '\treturn (0);\n}\n'
		} >"$BUILD/proto.c"
		if cc -w -I"$LIBFT" "$BUILD/proto.c" -o "$BUILD/proto" 2>"$BUILD/err/proto.txt"; then
			"$BUILD/proto" >"$BUILD/proto_bad.txt"
		else
			pre_ko "libft.h : impossible de comparer les prototypes (une declaration ne compile pas ?)"
			show_errors "$BUILD/err/proto.txt" 3
		fi
	fi
	[ "$pre" -eq 0 ] && printf "${GREEN}[ OK ]${RESET} fichiers et libft.h : noms, casse, compilation, garde d'inclusion\n"
	# Makefile / depot : seulement pour une verification complete (pas quand on cible une fonction) ; en parallele du reste
	PROJ_PID=""
	if [ -z "$wanted" ]; then
		project_check &
		PROJ_PID=$!
	fi
fi

# ---- 3. compilation de la libft (flags du sujet + sanitizers), un fichier par processus -------
[ "$OS" = "Darwin" ] && cc -c tests/real_malloc.c -o "$BUILD/real_malloc.o"
export SAN WRAP WRAPLD LIBBSD LIBFT BUILD TESTDIR TIMEOUT SYM NM_OK
cat >"$BUILD/cc_one.sh" <<'EOF'
#!/bin/sh
src="$1"
b="$(basename "${src%.c}")"
if cc -Wall -Wextra -Werror $SAN $WRAP -I"$LIBFT" -c "$src" -o "$BUILD/obj/$b.o" 2>"$BUILD/err/$b.txt"; then
	if [ "$NM_OK" = 1 ]; then
		nm "$BUILD/obj/$b.o" 2>/dev/null | awk '$2 == "T" { print $3 }' | sed "s/^$SYM//" >"$BUILD/sym/$b.txt"
	else
		echo "$b" >"$BUILD/sym/$b.txt"
	fi
else
	: >"$BUILD/err/$b.failed"
fi
EOF
find "$LIBFT" -maxdepth 1 -name 'ft_*.c' -print0 | xargs -0 -n 1 -P "$JOBS" sh "$BUILD/cc_one.sh"
nfiles=$(find "$LIBFT" -maxdepth 1 -name 'ft_*.c' | wc -l)
for symf in "$BUILD"/sym/*.txt; do
	[ -f "$symf" ] || continue
	if grep -qx main "$symf"; then
		pre_ko "$(basename "$symf" .txt).c : contient un main() (interdit dans la libft, il entre en conflit avec le programme de test)"
	fi
done
if [ "$nfiles" -eq 0 ] || ! ls "$BUILD"/obj/*.o >/dev/null 2>&1; then
	# rien de compile : archive avec un objet vide (ar refuse parfois une archive sans membre)
	echo | cc -x c -c - -o "$BUILD/obj/empty.o"
fi
ar rcs "$BUILD/libft.a" "$BUILD"/obj/*.o 2>/dev/null
cat "$BUILD"/sym/*.txt 2>/dev/null | sort -u >"$BUILD/defined.txt"

# ---- 4. choix des tests ------------------------------------------------------
if [ "$NULLMODE" = 1 ]; then
	echo "Mode --null : NULL en parametre (hors sujet, evite les mauvaises surprises)"
fi
[ -n "$wanted" ] || wanted="$ALL"

# compile et lance tous les tests en parallele (resultats dans build/) ; l'affichage ci-dessous se fait ensuite, dans l'ordre
cat >"$BUILD/test_one.sh" <<'EOF'
#!/bin/sh
name="$1"
test_c="$TESTDIR/test_ft_$name.c"
[ -f "$test_c" ] || exit 0
[ -f "$BUILD/err/ft_$name.failed" ] && exit 0
grep -qx "ft_$name" "$BUILD/defined.txt" || exit 0
bin="$BUILD/test_ft_$name"
if cc -Wall -Wextra -Wno-unused-function $SAN $WRAP -I"$LIBFT" -Itests "$test_c" \
	"$BUILD/libft.a" $WRAPLD $LIBBSD -o "$bin" 2>"$BUILD/err/test_$name.txt"; then
	echo 0 >"$BUILD/cc_$name"
	if command -v timeout >/dev/null 2>&1; then T=timeout; elif command -v gtimeout >/dev/null 2>&1; then T=gtimeout; else T=""; fi
	if [ -n "$T" ]; then
		"$T" "$TIMEOUT" "$bin" >"$BUILD/out_$name.txt" 2>"$BUILD/err_$name.txt"
	else
		perl -e '$s = shift; $p = fork(); if (!$p) { exec @ARGV or exit 127 } $SIG{ALRM} = sub { kill 9, $p; waitpid $p, 0; exit 124 }; alarm $s; waitpid $p, 0; exit($? & 127 ? 128 + ($? & 127) : $? >> 8)' "$TIMEOUT" "$bin" >"$BUILD/out_$name.txt" 2>"$BUILD/err_$name.txt"
	fi
	echo $? >"$BUILD/code_$name"
else
	echo 1 >"$BUILD/cc_$name"
fi
EOF
printf '%s\n' $wanted | xargs -n 1 -P "$JOBS" sh "$BUILD/test_one.sh"
[ -n "${PROJ_PID:-}" ] && project_report
echo

# ---- 5. un test = un programme, compile puis lance ---------------------------
passed=0
failed=0
skipped=0
ko_list=""
detailed=0
for name in $wanted; do
	test_c="$TESTDIR/test_ft_$name.c"
	if [ ! -f "$test_c" ]; then
		[ "$TESTDIR" = "tests" ] || continue
		printf "${RED}[ ?? ]${RESET} ft_%s : fonction inconnue (pas de test %s)\n" "$name" "$test_c"
		continue
	fi
	src="$LIBFT/ft_$name.c"
	obj="$BUILD/obj/ft_$name.o"
	body=""     # detail de l'execution (verifications KO, sanitizer) : limite a MAX_FUNCS fonctions
	status=""   # OK | KO | SKIP
	head=""     # texte de la ligne de statut
	extra=""    # lignes en dessous (deja indentees)
	issues=0
	pdef=$(grep -lx "ft_$name" "$BUILD"/sym/*.txt 2>/dev/null | head -n 1)
	pdef="$(basename "${pdef:-}" .txt)"

	# -- a. le fichier : absent, ne compile pas, ne definit pas la fonction
	if [ -f "$BUILD/err/ft_$name.failed" ]; then
		status=KO
		head="ft_$name.c ne compile pas (-Wall -Wextra -Werror)"
		extra="$extra
$(show_errors "$BUILD/err/ft_$name.txt" "$MAX_SHOWN")"
	elif [ -z "$pdef" ]; then
		if [ -f "$src" ] && ! grep -qxF "ft_$name.c" "$BUILD/dir.txt"; then
			status=KO
			head="ft_$name.c : mal nomme (trouve : $(grep -ix "ft_$name.c" "$BUILD/dir.txt" | head -n 1)), renomme-le : le testeur ne compile que ft_*.c"
		elif [ ! -f "$src" ]; then
			status=SKIP
			head="pas encore codee (ft_$name.c absent)"
		elif [ -s "$BUILD/sym/ft_$name.txt" ]; then
			status=KO
			head="ft_$name.c ne definit pas ft_$name"
			extra="$extra
        il definit : $(tr '\n' ' ' <"$BUILD/sym/ft_$name.txt")(faute de frappe dans le nom ?)"
		else
			status=SKIP
			head="pas encore codee (ft_$name.c ne contient aucune fonction)"
		fi
	fi

	# -- b. le nom du fichier, la declaration et le prototype
	if [ -z "$status" ]; then
		if [ "$pdef" != "ft_$name" ]; then
			issues=$((issues + 1))
			extra="$extra
        nom de fichier : ft_$name est definie dans $pdef.c, doit etre dans ft_$name.c"
		fi
		proto_of "$name"
		found="$(found_proto "$name")"
		if [ "$NULLMODE" = 0 ]; then
			if [ "$hdr_ok" = 1 ] && [ -z "$found" ]; then
				status=KO
				head="ft_$name n'est pas declaree dans libft.h"
				extra="$extra
        a ajouter : $p_sig;"
			elif grep -qx "$name" "$BUILD/proto_bad.txt"; then
				issues=$((issues + 1))
				extra="$extra
        prototype : attendu $p_sig
                    trouve  $found"
			fi
		fi
	fi

	# -- c. compiler et lancer le test
	if [ -z "$status" ]; then
		bin="$BUILD/test_ft_$name"
		if [ "$(cat "$BUILD/cc_$name" 2>/dev/null)" != 0 ]; then
			# non defini = ta fonction appelle une autre fonction de la libft pas encore codee ?
			awk '
				/undefined reference to/ { s = substr($0, index($0, "undefined reference to") + 22); if (match(s, /[A-Za-z_][A-Za-z0-9_]*/)) print substr(s, RSTART, RLENGTH) }
				/^ *".*", referenced from/ { s = $0; sub(/^ *"/, "", s); sub(/", referenced from.*$/, "", s); print s }' \
				"$BUILD/err/test_$name.txt" | sed "s/^$SYM//" | sort -u >"$BUILD/undef_$name.txt"
			if [ -s "$BUILD/undef_$name.txt" ]; then
				deps=""
				others=""
				for u in $(cat "$BUILD/undef_$name.txt"); do
					if is_libft_fn "$u"; then deps="$deps $u"; else others="$others $u"; fi
				done
				if [ -n "$others" ]; then
					status=KO
					head="symbole non defini :$others"
					extra="$extra
        ft_$name l'utilise mais aucun ft_*.c ne le definit (fichier qui ne s'appelle pas ft_*.c ? le testeur ne compile que ft_*.c)"
				else
					status=SKIP
					head="depend de$deps (pas encore codee) : pas testable"
				fi
			elif grep -q 'duplicate symbol\|multiple definition' "$BUILD/err/test_$name.txt"; then
				status=KO
				head="symbole defini 2 fois (un main() ou une fonction en double dans ta libft ?)"
				extra="$extra
$(grep 'duplicate symbol\|multiple definition' "$BUILD/err/test_$name.txt" | short | head -n 3 | sed 's/^/        /')"
			else
				status=KO
				head="le test ne compile pas : probablement un prototype different de libft.h"
				extra="$extra
$(show_errors "$BUILD/err/test_$name.txt" 3)"
			fi
		else
			code="$(cat "$BUILD/code_$name")"
			if [ "$code" = 124 ]; then
				# timeout : la machine etait peut-etre chargee par les autres tests, on relance celui-la seul
				run_timeout "$TIMEOUT" "$bin" >"$BUILD/out_$name.txt" 2>"$BUILD/err_$name.txt"
				code=$?
			fi
			counts="$(tail -n 1 "$BUILD/out_$name.txt" 2>/dev/null)"
			case "$code" in
			0)
				status=OK
				head="ft_$name  $counts"
				;;
			1)
				status=KO
				head="des verifications echouent ($counts)"
				;;
			42)
				status=KO
				head="erreur memoire / fuite / comportement indefini (sanitizer)"
				;;
			124)
				status=KO
				head="timeout (boucle infinie ?)"
				;;
			134 | 6)
				status=KO
				head="abort (free invalide, assert ?)"
				;;
			138 | 139 | 10 | 11)
				status=KO
				head="segfault (acces memoire invalide)"
				;;
			*)
				status=KO
				head="plantage (code $code)"
				;;
			esac
			if [ "$status" = KO ]; then
				body="$(decorate "$BUILD/err_$name.txt" "$test_c")"
				if [ -z "$body" ] && [ "$status" = KO ]; then
					body="$(head -n 8 "$BUILD/err_$name.txt" | cut -c 1-160)"
				fi
				[ -n "$body" ] && body="$(printf '%s\n' "$body" | sed 's/^/        /')"
			fi
		fi
	fi

	# -- d. des problemes de nom ou de prototype font echouer meme si les tests passent
	if [ "$status" = OK ] && [ "$issues" -gt 0 ]; then
		status=KO
		head="ft_$name  $counts OK mais non conforme au sujet :"
	elif [ "$status" = KO ] && [ "$issues" -gt 0 ]; then
		: # deja liste dans $extra
	fi

	# -- e. affichage
	case "$status" in
	OK)
		printf "${GREEN}[ OK ]${RESET} %s\n" "$head"
		passed=$((passed + 1))
		if [ "$VERBOSE" = 1 ]; then
			describe "$test_c" | while IFS= read -r l; do printf "        ${DIM}%s${RESET}\n" "$l"; done
		fi
		[ "$VERBOSE" = 1 ] && [ -n "$(printf '%s' "$extra" | tr -d ' \n')" ] && printf '%s\n' "$extra" | sed '/^$/d'
		;;
	SKIP)
		printf "${YELLOW}[ -- ]${RESET} ft_%s : %s\n" "$name" "$head"
		skipped=$((skipped + 1))
		;;
	KO)
		case "$head" in
		ft_*) printf "${RED}[ KO ]${RESET} %s\n" "$head" ;;
		*) printf "${RED}[ KO ]${RESET} ft_%s : %s\n" "$name" "$head" ;;
		esac
		failed=$((failed + 1))
		ko_list="$ko_list $name"
		detailed=$((detailed + 1))
		if [ "$detailed" -le "$MAX_FUNCS" ]; then
			printf "        ${DIM}%s${RESET}\n" "$(describe "$test_c" | head -n 1)"
			printf '%s\n%s\n' "$extra" "$body" | sed '/^[[:space:]]*$/d'
		else
			# trop de KO : une ligne par fonction, sauf les causes courtes (fichier, prototype, compilation)
			printf '%s\n' "$extra" | sed '/^[[:space:]]*$/d' | head -n 2
			printf "        ${DIM}(details : ./run_tests.sh %s)${RESET}\n" "$name"
		fi
		;;
	esac
done

# ---- 6. bilan ------------------------------------------------------------------
echo
printf "${GREEN}%d OK${RESET}, ${RED}%d KO${RESET}, ${YELLOW}%d pas codees${RESET}\n" \
	"$passed" "$failed" "$skipped"
if [ "$pre" -gt 0 ]; then
	printf "${RED}%d probleme(s) de fichiers / libft.h${RESET} (voir en haut)\n" "$pre"
fi
if [ -n "$ko_list" ]; then
	printf "A revoir :%s\n" "$ko_list"
	printf "${DIM}relancer avec le detail : ./run_tests.sh -v%s%s${RESET}\n" "$([ "$NULLMODE" = 1 ] && echo ' --null')" "$(echo $ko_list | cut -d' ' -f1-4 | sed 's/^/ /')"
fi
[ "$failed" -eq 0 ] && [ "$pre" -eq 0 ]
