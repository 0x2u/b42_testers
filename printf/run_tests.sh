#!/bin/sh
# run_tests.sh : verifie le Makefile, compile ton ft_printf avec les
# sanitizers, puis compare chaque conversion au vrai printf.
#
#   ./run_tests.sh                    tous les tests
#   ./run_tests.sh d x p              seulement %d, %x et %p
#   ./run_tests.sh --ub               cas hors sujet (NULL, "%" final...)
#   PRINTF=/chemin ./run_tests.sh     par defaut : le dossier d'ou tu lances le script
#
# Tes .c (y compris ceux du dossier libft/) sont recompiles ici (build/) avec
# -fsanitize=address : debordements, fuites et acces memoire
# invalides sont detectes meme si l affichage est bon.

BUILD="build"
TIMEOUT=10

# les tests, dans l'ordre du sujet
TESTS="c s p d i u x X percent mix"

GREEN="\033[32m"
RED="\033[31m"
YELLOW="\033[33m"
RESET="\033[0m"

# Sanitizer : seulement s'il se lie et se lance ici (sinon tests sans, avec un avertissement).
san_ok() {
	probe="$(mktemp)" || return 1
	printf 'int main(void){return 0;}\n' | cc -x c -fsanitize="$1" -o "$probe" - 2>/dev/null && "$probe" >/dev/null 2>&1
	rc=$?
	rm -f "$probe"
	return $rc
}
SAN="-g"
if san_ok address; then
	SAN="$SAN -fsanitize=address -fno-sanitize=signed-integer-overflow -fno-sanitize-recover=all"
else
	printf "${YELLOW}ASan indisponible ici : tests sans sanitizer, erreurs memoire non detectees${RESET}\n"
fi
export ASAN_OPTIONS="allocator_may_return_null=1:exitcode=42"
export LSAN_OPTIONS="exitcode=42"
export UBSAN_OPTIONS="print_stacktrace=1:exitcode=42"

START="$PWD" # le dossier d'ou tu lances le script (ton ft_printf)
cd "$(dirname "$0")" || exit 1
HERE="$(pwd)"
PRINTF="${PRINTF:-$START}"
if [ ! -f "$PRINTF/ft_printf.h" ]; then
	printf "${RED}ft_printf.h introuvable dans %s${RESET} (PRINTF=chemin)\n" "$PRINTF"
	exit 1
fi
PRINTF="$(cd "$PRINTF" && pwd)"

UB=0
if [ "$1" = "--ub" ]; then
	UB=1
	shift
fi

ok() { printf "${GREEN}[ OK ]${RESET} %s\n" "$1"; }
ko() { printf "${RED}[ KO ]${RESET} %s\n" "$1"; mk_fail=$((mk_fail + 1)); }

rm -rf "$BUILD"
mkdir -p "$BUILD/obj" "$BUILD/make"

# ---- 1. le Makefile, dans une copie de ton repo (le tien n'est pas touche) ---
echo "Makefile"
mk_fail=0
M="$BUILD/make"
(cd "$PRINTF" && tar cf - --exclude=.git --exclude="./$(basename "$HERE")" .) \
	| (cd "$M" && tar xf -)
if [ ! -f "$M/Makefile" ] && [ ! -f "$M/makefile" ]; then
	ko "pas de Makefile"
else
	make -C "$M" fclean >/dev/null 2>&1
	rm -f "$M/libftprintf.a"
	if ! make -C "$M" >"$BUILD/make.txt" 2>&1; then
		ko "make echoue"
		tail -n 15 "$BUILD/make.txt" | sed 's/^/        /'
	elif [ ! -f "$M/libftprintf.a" ]; then
		ko "make ne cree pas libftprintf.a a la racine"
	else
		if nm "$M/libftprintf.a" 2>/dev/null | grep -q " T ft_printf$"; then
			ok "make cree libftprintf.a (contient ft_printf)"
		else
			ko "libftprintf.a ne contient pas ft_printf"
		fi
		# chaque ligne de compilation doit avoir les 3 flags
		missing=$(grep -E '(^|[ /])(cc|gcc|clang)[[:space:]]' "$BUILD/make.txt" \
			| while read -r l; do
				case "$l" in *-Wall*) ;; *) echo "$l"; continue ;; esac
				case "$l" in *-Wextra*) ;; *) echo "$l"; continue ;; esac
				case "$l" in *-Werror*) ;; *) echo "$l" ;; esac
			done | head -n 1)
		if grep -qE '(^|[ /])(cc|gcc|clang)[[:space:]]' "$BUILD/make.txt"; then
			if [ -z "$missing" ]; then
				ok "compile avec cc -Wall -Wextra -Werror"
			else
				ko "flags -Wall -Wextra -Werror manquants : $missing"
			fi
		fi
		before=$(stat -c %y "$M/libftprintf.a")
		make -C "$M" >"$BUILD/make2.txt" 2>&1
		after=$(stat -c %y "$M/libftprintf.a" 2>/dev/null)
		if [ "$before" = "$after" ] && ! grep -qE '(^|[ /])(cc|gcc|clang|ar)[[:space:]]' "$BUILD/make2.txt"; then
			ok "pas de relink (2e make ne refait rien)"
		else
			ko "relink : le 2e make recompile ou refait l'archive"
			sed 's/^/        /' "$BUILD/make2.txt" | head -n 10
		fi
		make -C "$M" clean >/dev/null 2>&1
		if [ -n "$(find "$M" -name '*.o' | head -n 1)" ]; then
			ko "make clean laisse des .o"
		elif [ ! -f "$M/libftprintf.a" ]; then
			ko "make clean supprime libftprintf.a (c'est le role de fclean)"
		else
			ok "make clean"
		fi
		make -C "$M" fclean >/dev/null 2>&1
		if [ -f "$M/libftprintf.a" ]; then
			ko "make fclean ne supprime pas libftprintf.a"
		else
			ok "make fclean"
		fi
		if make -C "$M" re >/dev/null 2>&1 && [ -f "$M/libftprintf.a" ]; then
			ok "make re"
		else
			ko "make re"
		fi
	fi
fi
if grep -q "ft_printf[[:space:]]*(" "$PRINTF/ft_printf.h"; then
	ok "ft_printf.h contient le prototype"
else
	ko "ft_printf.h ne contient pas le prototype de ft_printf"
fi
echo

# ---- 2. compilation de tes sources (flags du sujet + sanitizers) -------------
# tous les .c du repo (libft/ compris), sauf ceux qui ont un main()
broken=0
incs=""
for d in $(find "$PRINTF" -name '*.h' -not -path '*/.git/*' \
	-not -path "$HERE/*" -exec dirname {} \; | sort -u); do
	incs="$incs -I$d"
done
for src in $(find "$PRINTF" -name '*.c' -not -path '*/.git/*' -not -path "$HERE/*"); do
	grep -qE '^[a-z ]*int[[:space:]]+main[[:space:]]*\(' "$src" && continue
	rel="${src#"$PRINTF"/}"
	obj="$BUILD/obj/$(printf "%s" "${rel%.c}" | tr '/' '_').o"
	if ! cc -Wall -Wextra -Werror $SAN $incs -c "$src" -o "$obj" 2>"$BUILD/err.txt"; then
		printf "${RED}[ERREUR]${RESET} compilation de %s\n" "$rel"
		sed 's/^/        /' "$BUILD/err.txt"
		broken=$((broken + 1))
	fi
done
ar rcs "$BUILD/libftprintf.a" "$BUILD"/obj/*.o 2>/dev/null || {
	printf "${RED}Aucun .c compile dans %s${RESET}\n" "$PRINTF"
	exit 1
}
if ! nm "$BUILD/libftprintf.a" 2>/dev/null | grep -q " T ft_printf$"; then
	printf "${RED}ft_printf n'est defini dans aucun .c${RESET}\n"
	exit 1
fi

# ---- 3. choix des tests ------------------------------------------------------
TESTDIR="tests"
if [ "$UB" -eq 1 ]; then
	TESTDIR="tests/ub"
	wanted="ub"
	echo "Mode --ub : cas que le sujet ne precise pas (seulement : pas de plantage)"
elif [ $# -gt 0 ]; then
	wanted=""
	for a in "$@"; do
		a="${a#%}"
		[ "$a" = "%" ] && a="percent"
		wanted="$wanted $a"
	done
else
	wanted="$TESTS"
fi

# ---- 4. un test = un programme, compile puis lance ---------------------------
label() { case "$1" in percent) echo "%%" ;; mix) echo "mix" ;; *) echo "%$1" ;; esac; }
[ "$UB" -eq 1 ] && label() { echo "$1"; }
passed=0
failed=0
for name in $wanted; do
	test_c="$TESTDIR/test_$name.c"
	if [ ! -f "$test_c" ]; then
		printf "${RED}[ ?? ]${RESET} %s : pas de test (%s)\n" "$name" "$test_c"
		continue
	fi
	bin="$BUILD/test_$name"
	if ! cc -Wall -Wextra -Wno-unused-function -Wno-format-zero-length \
		-Wno-format-overflow -Wno-format-truncation $SAN $incs -Itests \
		"$test_c" "$BUILD/libftprintf.a" -o "$bin" 2>"$BUILD/err.txt"; then
		printf "${RED}[ KO ]${RESET} %s : le test ne compile pas (ft_printf.h ?)\n" "$(label "$name")"
		head -n 15 "$BUILD/err.txt" | sed 's/^/        /'
		failed=$((failed + 1))
		continue
	fi
	output=$(timeout "$TIMEOUT" "$bin" 2>&1)
	code=$?
	case "$code" in
	0)
		printf "${GREEN}[ OK ]${RESET} %-8s %s\n" "$(label "$name")" "$(printf "%s" "$output" | tail -n 1)"
		passed=$((passed + 1))
		continue
		;;
	1) reason="des verifications echouent" ;;
	42) reason="erreur memoire / fuite / comportement indefini (sanitizer)" ;;
	124) reason="timeout (boucle infinie ?)" ;;
	*) reason="plantage (code $code)" ;;
	esac
	printf "${RED}[ KO ]${RESET} %s : %s\n" "$(label "$name")" "$reason"
	printf "%s\n" "$output" | head -n 40 | sed 's/^/        /'
	failed=$((failed + 1))
done

# ---- 5. bilan ------------------------------------------------------------------
echo
printf "${GREEN}%d OK${RESET}, ${RED}%d KO${RESET}" "$passed" "$failed"
[ "$mk_fail" -gt 0 ] && printf ", ${YELLOW}%d probleme(s) de Makefile${RESET}" "$mk_fail"
echo
[ "$failed" -eq 0 ] && [ "$broken" -eq 0 ] && [ "$mk_fail" -eq 0 ]
