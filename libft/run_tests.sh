#!/bin/sh
# run_tests.sh : compile ta libft avec les sanitizers, puis lance les tests.
#
#   ./run_tests.sh                  tous les tests
#   ./run_tests.sh strlen split     seulement ft_strlen et ft_split
#   ./run_tests.sh --null [...]     idem avec des NULL en parametre (parties 2 et 3)
#   LIBFT=/chemin/libft ./run_tests.sh   par defaut : le dossier d'ou tu lances le script
#
# Les ft_*.c de ta libft sont recompiles ici (build/) avec
# -fsanitize=address,undefined : debordements, fuites, comportements
# indefinis et free invalides sont detectes meme si le test "passe".
# (sans libubsan, comme sur les PC de 42 : address seul, avec un avertissement)

LIBFT="${LIBFT:-$PWD}" # par defaut : le dossier d'ou tu lances le script (ta libft)
BUILD="build"
TIMEOUT=5

# les fonctions, dans l'ordre du sujet
PART1="isalpha isdigit isalnum isascii isprint strlen memset bzero memcpy
memmove strlcpy strlcat toupper tolower strchr strrchr strncmp memchr memcmp
strnstr atoi calloc strdup"
PART2="substr strjoin strtrim split itoa strmapi striteri putchar_fd
putstr_fd putendl_fd putnbr_fd"
PART3="lstnew lstadd_front lstsize lstlast lstadd_back lstdelone lstclear
lstiter lstmap"

GREEN="\033[32m"
RED="\033[31m"
YELLOW="\033[33m"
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
# Portabilite : Linux (GNU ld) et macOS (ld64 : pas de --wrap, pas de libbsd, symboles prefixes par _, parfois pas de timeout)
OS="$(uname -s)"
if [ "$OS" = "Darwin" ]; then
	SYM="_"
	# pas de --wrap : on renomme malloc en __wrap_malloc dans les .c compiles ici (libft et tests) ; __real_malloc vient de tests/real_malloc.c
	WRAP="-Dmalloc=__wrap_malloc"
	WRAPLD="$BUILD/real_malloc.o"
	LIBBSD=""
else
	SYM=""
	WRAP=""
	WRAPLD="-Wl,--wrap=malloc"
	LIBBSD="-lbsd"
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
export ASAN_OPTIONS="allocator_may_return_null=1:max_malloc_fill_size=1048576:exitcode=42"
export LSAN_OPTIONS="exitcode=42"
export UBSAN_OPTIONS="print_stacktrace=1:exitcode=42"

cd "$(dirname "$0")" || exit 1
if [ ! -f "$LIBFT/libft.h" ]; then
	printf "${RED}libft.h introuvable dans %s${RESET} (LIBFT=chemin)\n" "$LIBFT"
	exit 1
fi

# ---- 1. compilation de la libft (flags du sujet + sanitizers) ----------------
rm -rf "$BUILD"
mkdir -p "$BUILD/obj"
[ "$OS" = "Darwin" ] && cc -c tests/real_malloc.c -o "$BUILD/real_malloc.o"
broken=0
for src in "$LIBFT"/ft_*.c; do
	[ -f "$src" ] || continue
	obj="$BUILD/obj/$(basename "${src%.c}").o"
	if ! cc -Wall -Wextra -Werror $SAN $WRAP -I"$LIBFT" -c "$src" -o "$obj" 2>"$BUILD/err.txt"; then
		printf "${RED}[ERREUR]${RESET} compilation de %s\n" "$src"
		sed 's/^/        /' "$BUILD/err.txt"
		broken=$((broken + 1))
	fi
done
ar rcs "$BUILD/libft.a" "$BUILD"/obj/*.o 2>/dev/null || {
	printf "${RED}Aucun ft_*.c compile dans %s${RESET}\n" "$LIBFT"
	exit 1
}
echo

# ---- 2. choix des tests ------------------------------------------------------
TESTDIR="tests"
if [ "$1" = "--null" ]; then
	TESTDIR="tests/null"
	shift
	echo "Mode --null : NULL en parametre (hors sujet, evite les mauvaises surprises)"
fi
if [ $# -gt 0 ]; then
	wanted=""
	for a in "$@"; do wanted="$wanted ${a#ft_}"; done
else
	wanted="$PART1 $PART2 $PART3"
fi

# ---- 3. un test = un programme, compile puis lance ---------------------------
passed=0
failed=0
skipped=0
for name in $wanted; do
	test_c="$TESTDIR/test_ft_$name.c"
	if [ ! -f "$test_c" ]; then
		[ "$TESTDIR" = "tests" ] || continue
		printf "${RED}[ ?? ]${RESET} ft_%s : pas de test (%s)\n" "$name" "$test_c"
		continue
	fi
	if ! nm "$BUILD/libft.a" 2>/dev/null | grep -q " T ${SYM}ft_$name\$"; then
		printf "${YELLOW}[ -- ]${RESET} ft_%s : pas encore codee\n" "$name"
		skipped=$((skipped + 1))
		continue
	fi
	bin="$BUILD/test_ft_$name"
	if ! cc -Wall -Wextra -Wno-unused-function $SAN $WRAP -I"$LIBFT" -Itests "$test_c" \
		"$BUILD/libft.a" $WRAPLD $LIBBSD -o "$bin" 2>"$BUILD/err.txt"; then
		printf "${RED}[ KO ]${RESET} ft_%s : le test ne compile pas (libft.h ?)\n" "$name"
		head -n 15 "$BUILD/err.txt" | sed 's/^/        /'
		failed=$((failed + 1))
		continue
	fi
	output=$(run_timeout "$TIMEOUT" "$bin" 2>&1)
	code=$?
	case "$code" in
	0)
		printf "${GREEN}[ OK ]${RESET} ft_%s  %s\n" "$name" "$(printf "%s" "$output" | tail -n 1)"
		passed=$((passed + 1))
		continue
		;;
	1) reason="des verifications echouent" ;;
	42) reason="erreur memoire / fuite / comportement indefini (sanitizer)" ;;
	124) reason="timeout (boucle infinie ?)" ;;
	*) reason="plantage (code $code)" ;;
	esac
	printf "${RED}[ KO ]${RESET} ft_%s : %s\n" "$name" "$reason"
	printf "%s\n" "$output" | head -n 40 | sed 's/^/        /'
	failed=$((failed + 1))
done

# ---- 4. bilan ------------------------------------------------------------------
echo
printf "${GREEN}%d OK${RESET}, ${RED}%d KO${RESET}, ${YELLOW}%d pas codees${RESET}\n" \
	"$passed" "$failed" "$skipped"
[ "$failed" -eq 0 ] && [ "$broken" -eq 0 ]
