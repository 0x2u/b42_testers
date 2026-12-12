#!/bin/sh
# run_tests.sh : verifie ton ft_printf (fichiers, header, Makefile, regles du sujet), le compile avec les sanitizers,
# puis compare chaque conversion au printf de la glibc (celui des PC de 42, meme sur Mac).
#
#   ./run_tests.sh                    tous les tests
#   ./run_tests.sh d x p              seulement %d, %x et %p
#   ./run_tests.sh -v [tests]         detaille : ce que fait chaque test, plus d'erreurs et de trace
#   ./run_tests.sh --ub               cas hors sujet (NULL, "%" final...)
#   PRINTF=/chemin ./run_tests.sh     par defaut : le dossier d'ou tu lances le script
#
# Etapes :
#   1. sujet : ft_printf.h et Makefile (noms, casse), header (compile seul, garde, prototype), Makefile (regles, cc -Wall -Wextra
#      -Werror, ar, pas de relink, clean/fclean/re, libftprintf.a a la racine), fonctions autorisees, README, depot
#   2. tes .c (libft/ compris) sont recompiles ici (build/) avec -Wall -Wextra -Werror et -fsanitize=address,undefined
#   3. chaque test est compile et lance en parallele ; le resultat est affiche par conversion

usage() {
	sed -n '2,15p' "$0" | sed 's/^# \{0,1\}//'
}

VERBOSE=0
UB=0
wanted=""
for a in "$@"; do
	case "$a" in
	-v | --verbose) VERBOSE=1 ;;
	--ub) UB=1 ;;
	-h | --help)
		usage
		exit 0
		;;
	-*)
		echo "option inconnue : $a (voir --help)"
		exit 2
		;;
	*)
		a="${a#%}"
		[ "$a" = "%" ] && a="percent"
		[ "$a" = "x" ] && a="hexlow"
		[ "$a" = "X" ] && a="hexup"
		wanted="$wanted $a"
		;;
	esac
done

TIMEOUT=10
# les tests, dans l'ordre du sujet
# x et X : fichiers test_hexlow.c / test_hexup.c (test_x.c et test_X.c se confondent sur un systeme de fichiers insensible a la casse : Mac)
TESTS="c s p d i u hexlow hexup percent mix malloc big"
ALLOWED="write malloc free"
if [ "$VERBOSE" = 1 ]; then
	MAX_SHOWN=8
	MAX_DETAIL=999
	MAX_SAN=40
else
	MAX_SHOWN=3
	MAX_DETAIL=5
	MAX_SAN=14
fi
export B42_MAX_SHOWN="$MAX_SHOWN"

GREEN="\033[32m"
RED="\033[31m"
YELLOW="\033[33m"
DIM="\033[2m"
RESET="\033[0m"

BUILD="build"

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
	printf "${YELLOW}UBSan indisponible ici (libubsan manquante) : seulement ASan${RESET}\n"
else
	KINDS=""
	printf "${YELLOW}ASan/UBSan indisponibles ici : tests sans sanitizer, erreurs memoire non detectees${RESET}\n"
fi
SAN="-g"
[ -n "$KINDS" ] && SAN="$SAN -fsanitize=$KINDS -fno-sanitize=signed-integer-overflow -fno-sanitize-recover=all"
export ASAN_OPTIONS="allocator_may_return_null=1:exitcode=42:abort_on_error=0"
export LSAN_OPTIONS="exitcode=42"
export UBSAN_OPTIONS="print_stacktrace=1:exitcode=42"

OS="$(uname -s)"
if [ "$OS" = "Darwin" ]; then
	SYM="_"
	# pas de --wrap : malloc/free sont renommes dans les .c compiles ici (les tiens, libft/ et les tests) ; les vrais viennent de
	# tests/real_wrap.c. Les wrappers comptent aussi les blocs jamais liberes : ASan ne detecte pas les fuites sur Mac.
	WRAP="-Dmalloc=__wrap_malloc -Dfree=__wrap_free"
	WRAPLD="$BUILD/real_wrap.o"
else
	SYM=""
	WRAP=""
	WRAPLD="-Wl,--wrap=malloc"
fi

# nm lit-il les objets d'ici ? Sinon ft_printf serait « definie nulle part » : on saute ces controles en le disant.
NM_OK=0
probe="$(mktemp -d)" && {
	printf 'int b42_probe(void){return 0;}\n' >"$probe/p.c"
	if cc -c "$probe/p.c" -o "$probe/p.o" 2>/dev/null && nm "$probe/p.o" 2>/dev/null | awk '$2 == "T" { print $3 }' | grep -qx "${SYM}b42_probe"; then
		NM_OK=1
	fi
	rm -rf "$probe"
}
if [ "$NM_OK" = 0 ]; then
	printf "${YELLOW}nm ne lit pas les objets sur cette machine (nm : %s) : controles ft_printf defini / fonctions interdites sautes${RESET}\n" "$(command -v nm || echo absent)"
fi
if command -v timeout >/dev/null 2>&1; then
	run_timeout() { timeout "$@"; }
elif command -v gtimeout >/dev/null 2>&1; then
	run_timeout() { gtimeout "$@"; }
else
	run_timeout() {
		perl -e '$s = shift; $p = fork(); if (!$p) { exec @ARGV or exit 127 } $SIG{ALRM} = sub { kill 9, $p; waitpid $p, 0; exit 124 }; alarm $s; waitpid $p, 0; exit($? & 127 ? 128 + ($? & 127) : $? >> 8)' "$@"
	}
fi
JOBS="$( (nproc || sysctl -n hw.ncpu || echo 4) 2>/dev/null | head -n 1)"
case "$JOBS" in '' | *[!0-9]* | 0) JOBS=4 ;; esac

START="$PWD" # le dossier d'ou tu lances le script (ton ft_printf)
case "${B42_EVENTS:-}" in '') unset B42_EVENTS ;; /*) ;; *) B42_EVENTS="$START/$B42_EVENTS" ;; esac
[ -z "${B42_EVENTS:-}" ] || export B42_EVENTS
cd "$(dirname "$0")" || exit 1
HERE="$(pwd)"
PRINTF="${PRINTF:-$START}"
if [ ! -d "$PRINTF" ] || { [ ! -f "$PRINTF/ft_printf.h" ] && [ ! -f "$PRINTF/Makefile" ]; }; then
	printf "${RED}ft_printf.h / Makefile introuvables dans %s${RESET} (PRINTF=chemin)\n" "$PRINTF"
	exit 1
fi
PRINTF="$(cd "$PRINTF" && pwd)"
[ "$UB" = 1 ] && wanted="ub"
[ -n "$wanted" ] || wanted="$TESTS"
TESTDIR="tests"
[ "$UB" = 1 ] && TESTDIR="tests/ub"

# ---- petits outils ---------------------------------------------------------------
pre=0
pre_ko() {
	printf "${RED}[ !! ]${RESET} %s\n" "$1"
	ev pre ko "$1"
	pre=$((pre + 1))
}

short() {
	awk -v p="$PRINTF/" '{ while ((i = index($0, p)) > 0) $0 = substr($0, 1, i - 1) substr($0, i + length(p)); print }'
}

show_errors() {
	total=$(grep -c 'error:\|\*\*\*\|Error [0-9]' "$1")
	if [ "$total" -gt 0 ]; then
		grep 'error:\|\*\*\*\|Error [0-9]' "$1" | short | head -n "$2" | sed 's/^/        /'
		[ "$total" -gt "$2" ] && printf '        ... et %d erreur(s) de plus\n' $((total - $2))
	else
		short <"$1" | head -n 5 | sed 's/^/        /'
	fi
}

# describe <test.c> : ce que fait le test (premier commentaire) ; avec -v aussi un point par groupe de verifications
describe() {
	awk -v v="$VERBOSE" '
		function clean(l) { sub(/^[ \t]*\/\*+[ \t]*/, "", l); sub(/^[ \t]*\*\*[ \t]?/, "", l); sub(/[ \t]*\*\/[ \t]*$/, "", l); return l }
		!done && NR == 1 { inb = 1 }
		inb && !done { t = t (t == "" ? "" : " ") clean($0); if ($0 ~ /\*\//) { done = 1; inb = 0; gsub(/  +/, " ", t); print substr(t, 1, 150) (length(t) > 150 ? "..." : "") } ; next }
		v == 1 && /^[ \t]+\/\* .* \*\/[ \t]*$/ { n++; if (n <= 14) print "- " clean($0) }' "$1"
}

# decorate <sortie stderr du test> <test.c> : verifications KO + trace sanitizer condensee (lignes de TON code seulement)
decorate() {
	awk -v testc="$2" -v maxsan="$MAX_SAN" '
	function base(p) { sub(/^.*\//, "", p); return p }
	function section(ln,   i) { for (i = ln; i >= 1; i--) if (i in cm) return cm[i]; return "" }
	function emit(l) { if (nsan < maxsan) print l; else cut++; nsan++ }
	BEGIN {
		while ((getline l < testc) > 0) {
			n++; src[n] = l
			if (l ~ /^[ \t]+\/\* .* \*\/[ \t]*$/) { c = l; sub(/^[ \t]*\/\* */, "", c); sub(/ *\*\/[ \t]*$/, "", c); cm[n] = c }
		}
	}
	/^  .*KO.* [^ ]+\.c:[0-9]+ / {
		print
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
		if (t ~ /Leak/) emit("            (chaque malloc doit avoir son free, aussi quand un malloc echoue)")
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
		if (loc ~ /^test_[a-zA-Z_0-9]*\.c:[0-9]+/) {
			if (!testframe) {
				testframe = 1
				ln = loc; sub(/^.*:/, "", ln); code = src[ln + 0]; sub(/^[ \t]*/, "", code)
				emit("              appele par " loc ((ln + 0) in src ? "  " code : ""))
			}
		} else if (loc ~ /\.c:[0-9]+$/) {
			if (frames++ < 4) emit("              dans " fn "  (" loc ")")
		}
		next
	}
	/^[ \t]*(SUMMARY|AddressSanitizer can not)/ { if (nsan == 0) emit("sanitizer : " $0); next }
	END { if (cut > 0) print "        (... " cut " lignes de trace de plus : -v)" }' "$1"
}

names_check() { # liste attendue (1 par ligne) dans $1, listing du dossier dans $2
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
			print "MISSING\t" e
		}
		for (k = 1; k <= nd; k++) {
			f = ent[k]
			if (f in isexp || f in fixed) continue
			if (f !~ /\.(h|H)$/ && f !~ /^[Mm]akefile/) continue
			best = ""; bd = 99
			for (i = 1; i <= nm; i++) {
				e = missing[i]
				if ((e ~ /\.h$/) != (f ~ /\.[hH]$/)) continue
				dd = lev(norm(f), norm(e))
				if (dd < bd) { bd = dd; best = e }
			}
			if (best != "" && bd <= 2) print "SIMILAR\t" f "\t" best
		}
	}' "$1" "$2"
}

# project_check : Makefile et depot, d'apres le sujet. Tout se passe dans une copie (build/make) : ton dossier n'est pas touche.
# Tourne en parallele du reste ; ses constats vont dans build/proj.txt (project_report les affiche).
project_check() {
	M="$BUILD/make"
	: >"$BUILD/proj.txt"
	pk() { printf '%s\n' "$1" >>"$BUILD/proj.txt"; }
	mk() { make -C "$M" "$@" >"$BUILD/mk.txt" 2>&1; }
	rm -rf "$M"
	mkdir -p "$M"
	(cd "$PRINTF" && tar cf - --exclude=.git --exclude="./$(basename "$HERE")" --exclude='*.o' --exclude='*.a' --exclude=a.out .) | (cd "$M" && tar xf -)
	if [ -f "$M/Makefile" ]; then
		grep -Eq '^NAME[[:space:]]*[:?+]?=' "$M/Makefile" || pk "Makefile : variable NAME absente"
		grep -Eq '^\$\((NAME)\)[[:space:]]*:' "$M/Makefile" || pk "Makefile : regle \$(NAME) absente"
		for r in all clean fclean re; do
			grep -Eq "^$r[[:space:]]*:" "$M/Makefile" || pk "Makefile : regle $r absente (obligatoire : \$(NAME), all, clean, fclean, re)"
		done
		grep -q 'libtool' "$M/Makefile" && pk "Makefile : libtool est interdit, utilise ar"
	fi
	# depot : fichiers hors sujet versionnes
	if git -C "$PRINTF" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
		extra=$(git -C "$PRINTF" ls-files . | grep -v -E '(^|/)Makefile$|\.[ch]$|^README\.md$|(^|/)\.gitignore$|^libft/(README|LICENSE)' | tr '\n' ' ')
		[ -z "$extra" ] || pk "fichiers versionnes hors sujet (Makefile, *.h, *.c, README.md seulement) : $extra"
	fi
	# README
	if [ ! -f "$PRINTF/README.md" ]; then
		pk "README.md absent (obligatoire a la racine)"
	else
		first=$(head -n 1 "$PRINTF/README.md")
		case "$first" in
		'*This activity has been created as part of the 42 curriculum by '*'*' | '_This activity has been created as part of the 42 curriculum by '*'_') ;;
		*) pk "README.md : la 1re ligne doit etre en italique : *This activity has been created as part of the 42 curriculum by <login>.*" ;;
		esac
		for sec in Description Instructions Resources; do
			grep -Eqi "^#+[[:space:]]*$sec" "$PRINTF/README.md" || pk "README.md : section \"$sec\" absente"
		done
		grep -Eqi 'algorithm|algorithme|data structure|structure de donn' "$PRINTF/README.md" || pk "README.md : l'explication et la justification de l'algorithme et de la structure de donnees manquent (obligatoire pour printf)"
	fi
	if [ ! -f "$M/Makefile" ]; then
		pk "Makefile : absent (obligatoire)"
		return
	fi
	if ! mk; then
		pk "make : echec de la compilation"
		show_errors "$BUILD/mk.txt" 3 >>"$BUILD/proj.txt"
		return
	fi
	[ -f "$M/libftprintf.a" ] || pk "make ne cree pas libftprintf.a a la racine du depot"
	[ "$NM_OK" = 0 ] || nm "$M/libftprintf.a" 2>/dev/null | grep -Eq " T _?ft_printf\$" || pk "libftprintf.a ne contient pas ft_printf"
	# pas de relink : un 2e make sans rien changer ne doit rien lancer (make -n : affiche sans executer)
	make -C "$M" -n >"$BUILD/mkr.txt" 2>&1
	if grep -Eq '(^|[[:space:]/])(cc|gcc|clang|ar)[[:space:]]' "$BUILD/mkr.txt"; then
		pk "Makefile : relink ! un 2e make sans rien changer recompile ou refait l'archive"
	fi
	# compilateur, flags (chaque ligne de compilation) et ar : ce que make lancerait depuis zero (-B : tout reconstruire)
	make -C "$M" -n -B >"$BUILD/mkn.txt" 2>&1
	if ! grep -Eq '(^|[[:space:]/])cc[[:space:]]' "$BUILD/mkn.txt"; then
		pk "Makefile : le sujet impose le compilateur cc (gcc / clang ecrits en dur ?)"
	fi
	missing=$(grep -E '(^|[[:space:]/])(cc|gcc|clang)[[:space:]].* -c ' "$BUILD/mkn.txt" | awk '
		!/-Wall/ { print "-Wall"; exit } !/-Wextra/ { print "-Wextra"; exit } !/-Werror/ { print "-Werror"; exit }')
	[ -z "$missing" ] || pk "Makefile : le flag $missing n'est pas passe a toutes les compilations"
	grep -Eq '(^|[[:space:]@])ar[[:space:]]' "$BUILD/mkn.txt" || pk "Makefile : la bibliotheque doit etre creee avec la commande ar"
	# clean / fclean / re
	mk clean
	if [ -n "$(find "$M" -name '*.o' 2>/dev/null | head -n 1)" ]; then pk "make clean : des .o restent"; fi
	[ -f "$M/libftprintf.a" ] || pk "make clean : ne doit pas supprimer libftprintf.a (c'est le role de fclean)"
	mk fclean
	[ -f "$M/libftprintf.a" ] && pk "make fclean : libftprintf.a n'est pas supprimee"
	make -C "$M" -n re >"$BUILD/mkre.txt" 2>&1
	if ! grep -Eq '(^|[[:space:]/])ar[[:space:]]' "$BUILD/mkre.txt" || ! grep -Eq '(^|[[:space:]/])(cc|gcc|clang)[[:space:]]' "$BUILD/mkre.txt"; then
		pk "make re : ne reconstruit pas la bibliotheque (fclean puis all ?)"
	fi
}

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
		ev pre ok "Makefile et depot : regles, pas de relink, cc -Wall -Wextra -Werror, ar, libftprintf.a, README"
		printf "${GREEN}[ OK ]${RESET} Makefile et depot : regles, pas de relink, cc -Wall -Wextra -Werror, ar, libftprintf.a, README\n"
	fi
}

rm -rf "$BUILD"
mkdir -p "$BUILD/obj" "$BUILD/err"
# evenements pour b42ui (ui/PROTOCOL.md) : sans B42_EVENTS, ev ne fait rien. Partage avec test_one.sh.
cat >"$BUILD/ev.sh" <<'EOF'
TAB="$(printf '\t')"
evc() { printf '%s' "$1" | tr '\t\r\n' '   ' | LC_ALL=C cut -b1-"${2:-160}"; }
ev() {
	[ -n "${B42_EVENTS:-}" ] || return 0
	_e="$1"
	_l="$1"
	shift
	_n=0
	for _f in "$@"; do
		_n=$((_n + 1))
		_m=160
		[ "$_e" = cov ] && [ "$_n" = 3 ] && _m=900
		_l="$_l$TAB$(evc "$_f" "$_m")"
	done
	printf '%s\n' "$_l" >>"$B42_EVENTS"
}
label() { case "$1" in percent) echo "%%" ;; hexlow) echo "%x" ;; hexup) echo "%X" ;; mix | malloc | big | ub) echo "$1" ;; *) echo "%$1" ;; esac; }
EOF
. "$BUILD/ev.sh"
if [ -n "${B42_EVENTS:-}" ] && ! ( : >"$B42_EVENTS" ) 2>/dev/null; then
	echo "B42_EVENTS : impossible d'ecrire $B42_EVENTS, pas d'evenements" >&2
	unset B42_EVENTS
fi
if [ -n "${B42_EVENTS:-}" ]; then
	shown="$PRINTF"
	case "$PRINTF" in "$HOME"/*) shown="~${PRINTF#"$HOME"}" ;; esac
	ev hello printf "$shown" "${KINDS:--}" "$PRINTF" "$HERE"
	cur_group=""
	declared=" "
	for name in $wanted; do
		case "$name" in mix | malloc | big) g="robustesse" ;; ub) g="hors sujet" ;; *) g="conversions" ;; esac
		[ "$g" = "$cur_group" ] || { ev group "$g"; cur_group="$g"; }
		case "$declared" in *" $name "*) continue ;; esac
		declared="$declared$name "
		ev fn "$(label "$name")"
	done
	ev layout grid
fi
# ev_abort <kind> <titre|explication> : plus aucun test ne sera lance, tout est KO
ev_abort() {
	[ -n "${B42_EVENTS:-}" ] || return 0
	n_abort=0
	declared=" "
	a_kind="$1"
	a_msg="$2"
	a_uf="-"
	a_ul=0
	# un de tes .c ne compile pas : on montre sa premiere erreur
	a_failed="$(ls "$BUILD"/err/*.failed 2>/dev/null | head -n 1)"
	if [ -n "$a_failed" ]; then
		a_first="$(grep -m 1 'error' "$BUILD/err/$(basename "$a_failed" .failed).txt")"
		if [ -n "$a_first" ]; then
			a_txt="${a_first#*error: }"
			a_kind=compile
			a_msg="Erreur de compilation|$a_txt"
			case "$a_txt" in *"No such file"*) a_kind=file; a_msg="Fichier absent|$a_txt" ;; esac
			a_path="${a_first%%:*}"
			a_rest="${a_first#*:}"
			a_ul="${a_rest%%:*}"
			case "$a_ul" in '' | *[!0-9]*) a_ul=0 ;; esac
			case "$a_path" in "$PRINTF"/*) a_uf="${a_path#"$PRINTF"/}" ;; *) a_uf="$(cat "$a_failed")"; a_ul=0 ;; esac
			a_msg="$(printf '%s' "$a_msg" | sed 's/|/ /2g')"
		fi
	fi
	for name in $wanted; do
		case "$declared" in *" $name "*) continue ;; esac
		declared="$declared$name "
		ev ko "$(label "$name")" - 0 - - - "$a_kind" "$a_uf" "$a_ul" 0 "$a_msg"
		n_abort=$((n_abort + 1))
	done
	ev done 0 "$n_abort" 0
}
printf "printf_test  %s  ${DIM}(sanitizers : %s)${RESET}\n" "$PRINTF" "${KINDS:-aucun}"

# les dossiers qui contiennent des .h (libft/ compris) : -I pour tout
incs=""
for d in $(find "$PRINTF" -name '*.h' -not -path '*/.git/*' -not -path "$HERE/*" -exec dirname {} \; | sort -u); do
	incs="$incs -I$d"
done

[ "$UB" = 0 ] && ev phase "verification du sujet : ft_printf.h, Makefile, depot"
# ---- 1. le sujet : fichiers, header -----------------------------------------------
if [ "$UB" = 0 ]; then
	printf '%s\n' ft_printf.h Makefile >"$BUILD/expected.txt"
	ls -1A "$PRINTF" >"$BUILD/dir.txt"
	names_check "$BUILD/expected.txt" "$BUILD/dir.txt" >"$BUILD/names.txt"
	pre0=$pre
	while IFS="$(printf '\t')" read -r kind a b; do
		case "$kind" in
		MISSING) pre_ko "$a : absent a la racine de $PRINTF" ;;
		CASE) pre_ko "$a : mauvaise casse, doit s'appeler $b (marche sur Mac, casse sur Linux / PC de 42)" ;;
		SIMILAR) pre_ko "$a : ressemble a $b (absent) : mauvais nom de fichier ?" ;;
		esac
	done <"$BUILD/names.txt"
	[ "$pre" = "$pre0" ] && ev pre ok "ft_printf.h et Makefile presents a la racine"
	# le header doit s'appeler ft_printf.h : s'il est mal nomme mais present sous un nom proche, on le teste quand meme
	if [ ! -f "$PRINTF/ft_printf.h" ]; then
		alt=$(awk -F'\t' '($1 == "SIMILAR" || $1 == "CASE") && $2 ~ /\.[hH]$/ { print $2; exit }' "$BUILD/names.txt")
		[ -n "$alt" ] && HDR="$alt"
	fi
	HDR="${HDR:-ft_printf.h}"
	if [ -f "$PRINTF/$HDR" ]; then
		hdr_ok=1
		pre0=$pre
		printf '#include "%s"\nint main(void) { return 0; }\n' "$HDR" >"$BUILD/hdr1.c"
		printf '#include "%s"\n#include "%s"\nint main(void) { return 0; }\n' "$HDR" "$HDR" >"$BUILD/hdr2.c"
		if ! cc -fsyntax-only -I"$PRINTF" $incs "$BUILD/hdr1.c" 2>"$BUILD/err/hdr1.txt"; then
			hdr_ok=0
			pre_ko "$HDR : ne compile pas tout seul (il doit inclure ce dont il a besoin : stdarg.h pour va_list...)"
			show_errors "$BUILD/err/hdr1.txt" 3
		elif ! cc -fsyntax-only -I"$PRINTF" $incs "$BUILD/hdr2.c" 2>"$BUILD/err/hdr2.txt"; then
			pre_ko "$HDR : inclus 2 fois il ne compile plus (garde d'inclusion #ifndef / #define / #endif manquante)"
			show_errors "$BUILD/err/hdr2.txt" 2
		elif ! grep -v '^[[:space:]]*\(/\*\|\*\)' "$PRINTF/$HDR" | grep -q 'ft_printf[[:space:]]*('; then
			pre_ko "$HDR : le prototype de ft_printf manque (attendu : int ft_printf(const char *, ...);)"
		else
			printf '#include "%s"\nint main(void)\n{\n\treturn (!__builtin_types_compatible_p(__typeof__(ft_printf), int(const char *, ...)));\n}\n' "$HDR" >"$BUILD/proto.c"
			if cc -w -I"$PRINTF" $incs "$BUILD/proto.c" -o "$BUILD/proto" 2>/dev/null && ! "$BUILD/proto"; then
				found=$(grep -v '^[[:space:]]*\(/\*\|\*\)' "$PRINTF/$HDR" | grep 'ft_printf[[:space:]]*(' | head -n 1 | tr -s ' \t' '  ' | sed 's/^ //')
				pre_ko "$HDR : prototype different du sujet : attendu  int ft_printf(const char *, ...), trouve  $found"
			fi
		fi
		[ "$pre" = "$pre0" ] && ev pre ok "$HDR : compile seul, garde d'inclusion, prototype de ft_printf"
	fi
	# le Makefile et le depot se verifient en parallele du reste
	PROJ_PID=""
	project_check &
	PROJ_PID=$!
fi

# ---- 2. compilation de tes sources (flags du sujet + sanitizers), un fichier par processus --------
ev phase "compilation de ton ft_printf (-Wall -Wextra -Werror, sanitizers)"
[ "$OS" = "Darwin" ] && cc -c tests/real_wrap.c -o "$BUILD/real_wrap.o"
export SAN WRAP WRAPLD PRINTF BUILD TESTDIR TIMEOUT SYM HERE
export INCS="$incs"
cat >"$BUILD/cc_one.sh" <<'EOF'
#!/bin/sh
src="$1"
rel="${src#"$PRINTF"/}"
b="$(printf "%s" "${rel%.c}" | tr '/' '_')"
if cc -Wall -Wextra -Werror $SAN $WRAP $INCS -c "$src" -o "$BUILD/obj/$b.o" 2>"$BUILD/err/$b.txt"; then
	# sans sanitizer : pour la liste des fonctions externes utilisees
	cc -Wall -Wextra -Werror $INCS -c "$src" -o "$BUILD/plain_$b.o" 2>/dev/null
else
	printf '%s\n' "$rel" >"$BUILD/err/$b.failed"
fi
EOF
# tous les .c du depot (libft/ compris), sauf ceux qui ont un main() et le dossier du testeur
find "$PRINTF" -name '*.c' -not -path '*/.git/*' -not -path "$HERE/*" | while read -r src; do
	grep -qE '^[a-z ]*int[[:space:]]+main[[:space:]]*\(' "$src" || printf '%s\n' "$src"
done | tr '\n' '\0' | xargs -0 -n 1 -P "$JOBS" sh "$BUILD/cc_one.sh"
nfiles=$(ls "$BUILD"/obj/*.o 2>/dev/null | wc -l | tr -d ' ')
broken=0
for f in "$BUILD"/err/*.failed; do
	[ -f "$f" ] || continue
	b="$(basename "$f" .failed)"
	pre_ko "$(cat "$f") ne compile pas (-Wall -Wextra -Werror)"
	show_errors "$BUILD/err/$b.txt" 3
	broken=$((broken + 1))
done
if [ "$nfiles" -eq 0 ]; then
	printf "${RED}Aucun .c compile dans %s${RESET}\n" "$PRINTF"
	ev_abort compile "Rien ne compile|aucun .c de ton projet n'a pu etre compile"
	exit 1
fi
ar rcs "$BUILD/libftprintf.a" "$BUILD"/obj/*.o 2>/dev/null
if [ "$NM_OK" = 1 ] && ! nm "$BUILD/libftprintf.a" 2>/dev/null | grep -Eq " T _?ft_printf\$"; then
	if [ "$broken" -gt 0 ]; then
		printf "${RED}Aucun test lance : ft_printf n'est pas compile (erreurs ci-dessus)${RESET}\n"
		ev_abort compile "ft_printf ne compile pas|erreurs de compilation dans tes .c (voir les verifications du haut)"
	else
		printf "${RED}ft_printf n'est defini dans aucun .c${RESET}\n"
		ev_abort file "ft_printf absente|ft_printf n'est definie dans aucun .c"
	fi
	exit 1
fi
[ "$broken" -gt 0 ] || ev pre ok "tes .c compilent avec -Wall -Wextra -Werror"

# fonctions externes : seulement write, malloc, free (et les fonctions de ta libft, qui sont dans le depot)
if [ "$UB" = 0 ]; then
	ls "$BUILD"/plain_*.o >/dev/null 2>&1 && {
		nm -u "$BUILD"/plain_*.o 2>/dev/null | awk 'NF >= 1 && $NF !~ /:$/ { print $NF }' | sed "s/^$SYM//" | sort -u >"$BUILD/undef.txt"
		nm "$BUILD"/plain_*.o 2>/dev/null | awk '$2 == "T" { print $3 }' | sed "s/^$SYM//" | sort -u >"$BUILD/defd.txt"
		bad=""
		for s in $(cat "$BUILD/undef.txt"); do
			case " $ALLOWED " in *" $s "*) continue ;; esac
			case "$s" in _stack_chk* | __stack_chk* | stack_chk*) continue ;; esac
			grep -qx "$s" "$BUILD/defd.txt" && continue
			bad="$bad $s"
		done
		if [ -z "$bad" ]; then
			ev pre ok "fonctions externes : seulement $ALLOWED (et ta libft)"
		else
			pre_ko "fonction(s) interdite(s) :$bad : seulement $ALLOWED (et ta libft) sont autorisees"
		fi
	}
fi

# ---- 3. tous les tests, en parallele ---------------------------------------------
cat >"$BUILD/test_one.sh" <<'EOF'
#!/bin/sh
name="$1"
test_c="$TESTDIR/test_$name.c"
[ -f "$test_c" ] || exit 0
. "$BUILD/ev.sh"
lab="$(label "$name")"
ev start "$lab"
bin="$BUILD/test_$name"
if cc -Wall -Wextra -Wno-unused-function -Wno-format-zero-length -Wno-format-overflow -Wno-format-truncation -Wno-format-security \
	-Wno-format-nonliteral -Wno-unused-value $SAN $WRAP $INCS -Itests "$test_c" "$BUILD/libftprintf.a" $WRAPLD -o "$bin" 2>"$BUILD/cc_$name.txt"; then
	echo 0 >"$BUILD/cc_$name"
	if command -v timeout >/dev/null 2>&1; then T=timeout; elif command -v gtimeout >/dev/null 2>&1; then T=gtimeout; else T=""; fi
	if [ -n "$T" ]; then
		B42_UNIT="$lab" B42_CUR="$BUILD/cur_$name" "$T" "$TIMEOUT" "$bin" >"$BUILD/out_$name.txt" 2>"$BUILD/err_$name.txt"
	else
		B42_UNIT="$lab" B42_CUR="$BUILD/cur_$name" perl -e '$s = shift; $p = fork(); if (!$p) { exec @ARGV or exit 127 } $SIG{ALRM} = sub { kill 9, $p; waitpid $p, 0; exit 124 }; alarm $s; waitpid $p, 0; exit($? & 127 ? 128 + ($? & 127) : $? >> 8)' "$TIMEOUT" "$bin" >"$BUILD/out_$name.txt" 2>"$BUILD/err_$name.txt"
	fi
	rc=$?
	echo $rc >"$BUILD/code_$name"
	nchk="$(tail -n 1 "$BUILD/out_$name.txt" 2>/dev/null)"
	nchk="${nchk#*/}"
	case "$nchk" in '' | *[!0-9]*) nchk=0 ;; esac
	ev fin "$lab" "$rc" "$nchk"
else
	echo 1 >"$BUILD/cc_$name"
fi
EOF
ev phase "tests : un programme par conversion, compile avec les sanitizers"
printf '%s\n' $wanted | xargs -n 1 -P "$JOBS" sh "$BUILD/test_one.sh"
[ -n "${PROJ_PID:-}" ] && project_report
# va_list passe par valeur : marche sur x86_64 (PC de 42), pas sur ARM (Mac M1/M2...) ni sur d'autres plateformes
vanote=$(find "$PRINTF" \( -name '*.c' -o -name '*.h' \) -not -path '*/.git/*' -not -path "$HERE/*" -print0 2>/dev/null \
	| xargs -0 grep -nE '\(([^()]*,)?[[:space:]]*va_list[[:space:]]+[A-Za-z_][A-Za-z_0-9]*[[:space:]]*(,|\))' 2>/dev/null | short | head -n 2)
if [ -n "$vanote" ]; then
	printf "${YELLOW}[ -- ]${RESET} note : un va_list est passe PAR VALEUR a une fonction :\n"
	printf '%s\n' "$vanote" | sed 's/^/        /'
	printf "        sur x86_64 (PC de 42) ca marche, sur ARM (Mac M1/M2...) chaque appel relit le meme argument : les KO ci-dessous viennent de la.\n"
	printf "        passe un va_list * (ou utilise va_copy) pour que ca marche partout.\n"
fi
echo
[ "$UB" = 1 ] && echo "Mode --ub : cas que le sujet ne precise pas (seulement : pas de plantage)"

# ---- 4. affichage par test -------------------------------------------------------
passed=0
failed=0
skipped=0
ko_list=""
detailed=0

# couverture de l'appel fautif d'un test a valeur fausse : tester.h, compile avec -DB42_COV_BUILD, remet les compteurs de gcov
# a zero avant chaque appel teste et les ecrit a la 1re verification qui rate (B42_COV=1). Tes .c sont recompiles avec
# --coverage dans build/cov/<unite>/. Seulement avec gcc/clang + gcov, au plus COV_MAX unites, jamais de sortie ni d'effet sur
# le resultat.
COV_MAX=6
cov_n=0
COV_GCOV=""
COV_CHECKED=""
cov_try() {
	rm -f "$BUILD/cov/probe/p.c.gcov"
	(cd "$BUILD/cov/probe" && run_timeout 10 $1 -o . p.c) >/dev/null 2>&1 && [ -f "$BUILD/cov/probe/p.c.gcov" ] && COV_GCOV="$1"
}
cov_probe() {
	COV_CHECKED=1
	mkdir -p "$BUILD/cov/probe" || return 0
	printf 'int main(void)\n{\n\treturn (0);\n}\n' >"$BUILD/cov/probe/p.c"
	cc $SAN --coverage "$BUILD/cov/probe/p.c" -o "$BUILD/cov/probe/p" >/dev/null 2>&1 || return 0
	run_timeout 5 "$BUILD/cov/probe/p" >/dev/null 2>&1 || return 0
	case "$(cc --version 2>&1)" in
	*clang*) cov_try "llvm-cov gcov" || cov_try "xcrun llvm-cov gcov" || cov_try gcov ;;
	*) cov_try gcov ;;
	esac
	return 0
}
# cov_run <nom> <label> <test.c> : ecrit l'evenement cov (un seul fichier : celui ou l'appel fautif a execute le plus de lignes)
cov_run() {
	[ -n "$COV_CHECKED" ] || cov_probe
	[ -n "$COV_GCOV" ] || return 0
	[ "$cov_n" -lt "$COV_MAX" ] || return 0
	cov_n=$((cov_n + 1))
	cvd="$BUILD/cov/$1"
	rm -rf "$cvd"
	mkdir -p "$cvd/obj" "$cvd/g" || return 0
	find "$PRINTF" -name '*.c' -not -path '*/.git/*' -not -path "$HERE/*" | while read -r src; do
		grep -qE '^[a-z ]*int[[:space:]]+main[[:space:]]*\(' "$src" || printf '%s\n' "$src"
	done >"$cvd/srcs.txt"
	while read -r src; do
		rel="${src#"$PRINTF"/}"
		b="$(printf "%s" "${rel%.c}" | tr '/' '_')"
		cc -Wall -Wextra -Werror $SAN $WRAP --coverage $incs -c "$src" -o "$cvd/obj/$b.o" >/dev/null 2>&1 || return 0
	done <"$cvd/srcs.txt"
	ar rcs "$cvd/libftprintf.a" "$cvd"/obj/*.o >/dev/null 2>&1 || return 0
	cc -Wall -Wextra -Wno-unused-function -Wno-format-zero-length -Wno-format-overflow -Wno-format-truncation -Wno-format-security \
		-Wno-format-nonliteral -Wno-unused-value $SAN $WRAP --coverage -DB42_COV_BUILD $incs -Itests "$3" "$cvd/libftprintf.a" \
		$WRAPLD -o "$cvd/bin" >/dev/null 2>&1 || return 0
	(
		B42_EVENTS=""
		B42_UNIT="$2"
		B42_COV=1
		export B42_EVENTS B42_UNIT B42_COV
		run_timeout 3 "$cvd/bin" >/dev/null 2>&1
	)
	: >"$cvd/best.txt"
	while read -r src; do
		rel="${src#"$PRINTF"/}"
		b="$(printf "%s" "${rel%.c}" | tr '/' '_')"
		[ -f "$cvd/obj/$b.gcda" ] || continue
		mkdir -p "$cvd/g/$b"
		(cd "$cvd/g/$b" && run_timeout 10 $COV_GCOV -o "$PWD/../../obj/$b.o" "$src") >/dev/null 2>&1
		[ -f "$cvd/g/$b/$(basename "$src").gcov" ] || continue
		awk -F: -v f="$rel" -v T="$TAB" '
			{
				c = $1; gsub(/ /, "", c); ln = $2 + 0
				if (ln <= 0 || c == "-") next
				if (c ~ /^#+$/ || c ~ /^=+$/) { c = 0; unc++ }
				else if (c ~ /^[0-9]+\*?$/) { sub(/\*/, "", c); if (c + 0 > 0) ex++ }
				else next
				p = ln "=" c
				if (length(spec) + length(p) + 1 > 900) next
				spec = spec (spec == "" ? "" : ",") p
			}
			END { print ex + 0 T unc + 0 T f T spec }' "$cvd/g/$b/$(basename "$src").gcov" >>"$cvd/best.txt"
	done <"$cvd/srcs.txt"
	best="$(sort -t "$TAB" -k1,1nr -k2,2nr "$cvd/best.txt" | head -n 1)"
	[ -n "$best" ] || return 0
	IFS="$TAB" read -r cv_ex cv_unc cv_file cv_spec <<EOF
$best
EOF
	[ "$cv_ex" -gt 0 ] 2>/dev/null && [ -n "$cv_spec" ] && ev cov "$2" "$cv_file" "$cv_spec"
	return 0
}

# san_parse <stderr du test> : une ligne (tab) ty rw sz wh ufile uline aline tline octets blocs texte, "-"/0 si inconnu
san_parse() {
	awk -v p="$PRINTF/" '
	function rel(f) { return substr(f, length(p) + 1) }
	function frame(   t, a, n, loc, f, l) {
		t = $0; sub(/^[ \t]*#[0-9]+ 0x[0-9a-f]+ in /, "", t)
		n = split(t, a, " "); loc = a[n]
		if (loc ~ /:[0-9]+:[0-9]+$/) sub(/:[0-9]+$/, "", loc)
		if (loc !~ /:[0-9]+$/) return
		l = loc; sub(/^.*:/, "", l); f = loc; sub(/:[0-9]+$/, "", f)
		if (f ~ /(^|\/)tests\/(ub\/)?test_[A-Za-z0-9_]+\.c$/) { if (!tl && sect != "freed") tl = l }
		else if (index(f, p) == 1) {
			if (sect == "err") { if (!uf) { uf = rel(f); ul = l } }
			else if (sect == "alloc" || sect == "leak") { if (!af) { af = l; afile = rel(f) } }
		}
	}
	BEGIN { OFS = "\t"; sect = "err" }
	/ERROR: LeakSanitizer/ { if (!ty) ty = "leak"; sect = "err"; next }
	/ERROR: AddressSanitizer: / {
		if (!ty) {
			t = $0; sub(/^.*AddressSanitizer: /, "", t)
			if (t ~ /^attempting double-free/) ty = "double-free"
			else if (t ~ /^attempting free on address/) ty = "bad-free"
			else { sub(/[ :].*$/, "", t); ty = t }
		}
		sect = "err"; next
	}
	/runtime error: / {
		if (match($0, /[^ ]+:[0-9]+:[0-9]+: runtime error: /)) {
			m = substr($0, RSTART, RLENGTH); if (!ub) ub = substr($0, RSTART + RLENGTH)
			loc = m; sub(/: runtime error: $/, "", loc); sub(/:[0-9]+$/, "", loc)
			l = loc; sub(/^.*:/, "", l); f = loc; sub(/:[0-9]+$/, "", f)
			if (!ty) { ty = "ubsan"; if (index(f, p) == 1) { uf = rel(f); ul = l } }
		}
		sect = "err"; next
	}
	/allocated by thread/ { sect = "alloc"; next }
	/freed by thread/ { sect = "freed"; next }
	/(Direct|Indirect) leak of/ { sect = "leak"; next }
	/^[ \t]*(READ|WRITE) of size/ { if (!rw) { rw = $1; sz = $4 } next }
	/ bytes (after|before|inside)/ { if (!wh) { wh = ($0 ~ / bytes after /) ? "after" : ($0 ~ / bytes before /) ? "before" : "inside" } next }
	/^[ \t]*#[0-9]+ 0x/ { frame(); next }
	/SUMMARY: .*byte\(s\) leaked in/ {
		if (match($0, /[0-9]+ byte\(s\) leaked in [0-9]+ allocation\(s\)/)) { split(substr($0, RSTART, RLENGTH), a, " "); bl = a[1]; al = a[5] }
		next
	}
	/^  fuite / { ty = "fuite"; al = $3; next }
	/par exemple alloue dans / { ub = $NF; next }
	END {
		if (ty == "leak" && uf == "" && afile != "") { uf = afile; ul = af }
		if (af != "" && afile != uf) af = 0   # aline : meme fichier que ufile, sinon 0
		print (ty == "" ? "-" : ty), (rw == "" ? "-" : rw), (sz == "" ? "-" : sz), (wh == "" ? "-" : wh), (uf == "" ? "-" : uf), ul + 0, af + 0, tl + 0, (bl == "" ? 0 : bl), (al == "" ? 0 : al), (ub == "" ? "-" : ub)
	}' "$1"
}

# ev_fail <nom> <label> <test.c> <code de retour> : le ko d'une unite qui a plante, boucle, ou dont un sanitizer a parle
ev_fail() {
	[ -n "${B42_EVENTS:-}" ] || return 0
	f_name="$1"
	f_lab="$2"
	f_tc="$3"
	f_code="$4"
	cf="$f_tc"
	cl=0
	ce="-"
	if [ -s "$BUILD/cur_$f_name" ]; then
		IFS="$TAB" read -r cf cl ce <"$BUILD/cur_$f_name"
		case "$cl" in '' | *[!0-9]*) cl=0 ;; esac
	fi
	case "$f_code" in
	1)
		line="$(awk -F'\t' -v l="$f_lab" '$1 == "ko" && $2 == l { print; exit }' "$B42_EVENTS")"
		if [ -n "$line" ]; then
			printf '%s\n' "$line" >>"$B42_EVENTS"
		else
			ev ko "$f_lab" "$cf" "$cl" "$ce" - - value - 0 0 "-"
		fi
		return 0
		;;
	124)
		ev ko "$f_lab" "$cf" "$cl" "$ce" - - timeout - 0 0 "Timeout|plus de ${TIMEOUT}s : boucle infinie ?"
		return 0
		;;
	esac
	parsed="$(san_parse "$BUILD/err_$f_name.txt")"
	IFS="$TAB" read -r ty rw sz wh uf ul af tl bl al ub <<EOF
$parsed
EOF
	if [ "$tl" != 0 ]; then
		cf="$f_tc"
		cl="$tl"
		ce="$(sed -n "${tl}p" "$f_tc" | sed 's/^[[:space:]]*//')"
	fi
	un="octets"
	[ "$sz" = 1 ] && un="octet"
	case "$rw" in READ) verb="lecture" ;; WRITE) verb="ecriture" ;; *) verb="acces" ;; esac
	case "$wh" in after) where="apres la fin du bloc" ;; before) where="avant le debut du bloc" ;; *) where="hors du bloc" ;; esac
	kind=sanitizer
	title="AddressSanitizer : $ty"
	expl="erreur memoire detectee par AddressSanitizer"
	case "$ty" in
	-)
		kind=crash
		case "$f_code" in
		134 | 6) title="Abort"; expl="abort() : free invalide, assert ?" ;;
		138 | 139 | 10 | 11) title="Segfault"; expl="acces memoire invalide (pointeur NULL ?)" ;;
		*) title="Plantage"; expl="code de retour $f_code" ;;
		esac
		;;
	SEGV) kind=crash; title="Segfault"; expl="acces memoire invalide (pointeur NULL ou non initialise ?)" ;;
	stack-overflow) kind=crash; title="Pile saturee"; expl="recursion sans fin ?" ;;
	heap-buffer-overflow) expl="$verb de $sz $un $where" ;;
	heap-use-after-free) expl="$verb de $sz $un dans un bloc deja libere" ;;
	stack-buffer-overflow | stack-buffer-underflow) expl="$verb de $sz $un hors d'un tableau de la pile" ;;
	global-buffer-overflow) expl="$verb de $sz $un hors d'une variable globale" ;;
	stack-use-after-return | stack-use-after-scope) expl="variable locale utilisee apres la fin de sa portee" ;;
	double-free) expl="free d'un bloc deja libere" ;;
	bad-free) expl="free d'un pointeur qui ne vient pas de malloc" ;;
	leak) title="LeakSanitizer : fuite memoire"; expl="$bl octet(s) alloue(s) puis jamais libere(s) ($al bloc(s))" ;;
	fuite)
		title="Fuite memoire"
		expl="$al bloc(s) alloue(s) avec malloc, jamais libere(s)"
		if [ "$ub" != - ] && [ "$uf" = - ]; then
			hit="$(find "$PRINTF" -name '*.c' -not -path '*/.git/*' -not -path "$HERE/*" -exec grep -nE "^[A-Za-z_][A-Za-z_0-9 *]*[ *]$ub\(" {} /dev/null \; | head -n 1)"
			if [ -n "$hit" ]; then
				uf="${hit%%:*}"
				ul="${hit#*:}"
				ul="${ul%%:*}"
				uf="${uf#"$PRINTF"/}"
				af="$ul"
			fi
		fi
		;;
	ubsan)
		title="UBSan : comportement indefini"
		expl="$ub"
		case "$ub" in
		"load of null pointer"*) kind=crash; title="Segfault : pointeur NULL"; expl="lecture a travers un pointeur NULL" ;;
		"store to null pointer"*) kind=crash; title="Segfault : pointeur NULL"; expl="ecriture a travers un pointeur NULL" ;;
		esac
		;;
	esac
	if [ "$kind" = sanitizer ] && { [ "$uf" = - ] || [ "$ul" = 0 ]; }; then
		kind=crash
	fi
	title="$(printf '%s' "$title" | tr '|' '/')"
	expl="$(printf '%s' "$expl" | tr '|' '/')"
	ev ko "$f_lab" "$cf" "$cl" "$ce" - - "$kind" "$uf" "$ul" "$af" "$title|$expl"
}

# ev_compile <nom> <label> <test.c> <symboles non definis> : le test ne compile / ne lie pas
ev_compile() {
	[ -n "${B42_EVENTS:-}" ] || return 0
	c_uf="-"
	c_ul=0
	c_file="$3"
	c_line=0
	c_kind=compile
	c_errtxt="$BUILD/cc_$1.txt"
	c_failed="$(ls "$BUILD"/err/*.failed 2>/dev/null | head -n 1)"
	# un de tes .c ne compile pas : c'est lui la cause des symboles manquants
	[ -n "$c_failed" ] && c_errtxt="$BUILD/err/$(basename "$c_failed" .failed).txt"
	if [ -n "$4" ] && [ -z "$c_failed" ]; then
		c_msg="Symbole non defini|$4 : une fonction appelee n'est dans aucun .c"
	else
		first="$(grep -m 1 'error' "$c_errtxt")"
		c_txt="${first#*error: }"
		c_path="${first%%:*}"
		c_rest="${first#*:}"
		c_l="${c_rest%%:*}"
		case "$c_l" in '' | *[!0-9]*) c_l=0 ;; esac
		case "$c_path" in
		"$PRINTF"/*)
			c_uf="${c_path#"$PRINTF"/}"
			c_ul="$c_l"
			;;
		tests/*)
			c_file="$c_path"
			c_line="$c_l"
			;;
		esac
		c_msg="Erreur de compilation|$c_txt"
		case "$c_txt" in
		*"No such file"*) c_kind=file; c_msg="Fichier absent|$c_txt" ;;
		*"ft_printf"*"conflicting types"* | *"conflicting types for"*"ft_printf"* | *"implicit declaration of function"*"ft_printf"* | *"too many arguments"*"ft_printf"*) c_kind=file; c_msg="Prototype de ft_printf|$c_txt" ;;
		esac
	fi
	c_msg="$(printf '%s' "$c_msg" | sed 's/|/ /2g')"
	ev ko "$2" "$c_file" "$c_line" - - - "$c_kind" "$c_uf" "$c_ul" 0 "$c_msg"
}

for name in $wanted; do
	test_c="$TESTDIR/test_$name.c"
	lab="$(label "$name")"
	if [ ! -f "$test_c" ]; then
		printf "${RED}[ ?? ]${RESET} %s : test inconnu (pas de %s)\n" "$lab" "$test_c"
		ev skip "$lab" "test inconnu (pas de $test_c)"
		skipped=$((skipped + 1))
		continue
	fi
	if [ "$(cat "$BUILD/cc_$name" 2>/dev/null)" != 0 ]; then
		failed=$((failed + 1))
		ko_list="$ko_list $name"
		undef=$(awk '
			/undefined reference to/ { s = substr($0, index($0, "undefined reference to") + 22); if (match(s, /[A-Za-z_][A-Za-z0-9_]*/)) print substr(s, RSTART, RLENGTH) }
			/^ *".*", referenced from/ { s = $0; sub(/^ *"/, "", s); sub(/", referenced from.*$/, "", s); print s }' \
			"$BUILD/cc_$name.txt" | sed "s/^$SYM//" | sort -u | tr '\n' ' ')
		if [ -n "$undef" ]; then
			printf "${RED}[ KO ]${RESET} %-8s symbole(s) non defini(s) : %s(une fonction appelee n est dans aucun .c ?)\n" "$lab" "$undef"
		else
			printf "${RED}[ KO ]${RESET} %-8s le test ne compile pas (ft_printf.h ?)\n" "$lab"
			show_errors "$BUILD/cc_$name.txt" 3
		fi
		ev_compile "$name" "$lab" "$test_c" "$undef"
		continue
	fi
	code="$(cat "$BUILD/code_$name")"
	rerun=0
	if [ "$code" = 124 ]; then
		# timeout : la machine etait peut-etre chargee par les autres tests, on relance celui-la seul
		run_timeout "$TIMEOUT" "$BUILD/test_$name" >"$BUILD/out_$name.txt" 2>"$BUILD/err_$name.txt"
		code=$?
		rerun=1
	fi
	counts="$(tail -n 1 "$BUILD/out_$name.txt" 2>/dev/null)"
	nchk="${counts#*/}"
	case "$nchk" in '' | *[!0-9]*) nchk=0 ;; esac
	[ "$rerun" = 1 ] && ev fin "$lab" "$code" "$nchk"
	case "$code" in
	0)
		if [ "${counts#*/}" = 0 ]; then
			printf "${GREEN}[ OK ]${RESET} %-8s ${DIM}ton ft_printf n'utilise pas malloc : rien a verifier${RESET}\n" "$lab"
		else
			printf "${GREEN}[ OK ]${RESET} %-8s %s verifications\n" "$lab" "${counts#*/}"
		fi
		passed=$((passed + 1))
		ev ok "$lab" "$nchk"
		if [ "$VERBOSE" = 1 ]; then
			describe "$test_c" | while IFS= read -r l; do printf "        ${DIM}%s${RESET}\n" "$l"; done
		fi
		continue
		;;
	1) head="des verifications echouent ($counts)" ;;
	42) head="erreur memoire / fuite / comportement indefini (sanitizer)" ;;
	124) head="timeout (boucle infinie ?)" ;;
	134 | 6) head="abort (free invalide, assert ?)" ;;
	138 | 139 | 10 | 11) head="segfault (acces memoire invalide)" ;;
	*) head="plantage (code $code)" ;;
	esac
	failed=$((failed + 1))
	ko_list="$ko_list $name"
	printf "${RED}[ KO ]${RESET} %-8s %s\n" "$lab" "$head"
	ev_fail "$name" "$lab" "$test_c" "$code"
	[ "$code" = 1 ] && [ -n "${B42_EVENTS:-}" ] && cov_run "$name" "$lab" "$test_c"
	detailed=$((detailed + 1))
	if [ "$detailed" -le "$MAX_DETAIL" ]; then
		printf "        ${DIM}%s${RESET}\n" "$(describe "$test_c" | head -n 1)"
		body="$(decorate "$BUILD/err_$name.txt" "$test_c")"
		[ -n "$body" ] || body="$(head -n 8 "$BUILD/err_$name.txt" | cut -c 1-160)"
		printf '%s\n' "$body" | sed '/^[[:space:]]*$/d; s/^/        /'
	else
		printf "        ${DIM}(details : ./run_tests.sh %s)${RESET}\n" "$name"
	fi
done
ev done "$passed" "$failed" "$skipped"

# ---- 5. bilan --------------------------------------------------------------------
echo
printf "${GREEN}%d OK${RESET}, ${RED}%d KO${RESET}\n" "$passed" "$failed"
if [ "$pre" -gt 0 ]; then
	printf "${RED}%d probleme(s) du sujet / de Makefile / de fichiers${RESET} (voir en haut)\n" "$pre"
fi
if [ -n "$ko_list" ]; then
	printf "A revoir :%s\n" "$ko_list"
	printf "${DIM}relancer avec le detail : ./run_tests.sh -v%s${RESET}\n" "$(echo $ko_list | cut -d' ' -f1-3 | sed 's/^/ /')"
fi
[ "$failed" -eq 0 ] && [ "$pre" -eq 0 ]
