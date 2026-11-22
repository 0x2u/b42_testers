#!/bin/sh
# run_tests.sh : compile ta libft avec les sanitizers, puis lance les tests.
#
#   ./run_tests.sh                  tous les tests
#   ./run_tests.sh strlen split     seulement ft_strlen et ft_split
#   ./run_tests.sh --null [...]     idem avec des NULL en parametre (parties 2 et 3)
#   LIBFT=/chemin/libft ./run_tests.sh   si ta libft n'est pas dans ../libft
#
# Les ft_*.c de ta libft sont recompiles ici (build/) avec
# -fsanitize=address,undefined : debordements, fuites, comportements
# indefinis et free invalides sont detectes meme si le test "passe".

LIBFT="${LIBFT:-../libft}"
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

SAN="-g -fsanitize=address,undefined -fno-sanitize=signed-integer-overflow -fno-sanitize-recover=all"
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
broken=0
for src in "$LIBFT"/ft_*.c; do
	[ -f "$src" ] || continue
	obj="$BUILD/obj/$(basename "${src%.c}").o"
	if ! cc -Wall -Wextra -Werror $SAN -I"$LIBFT" -c "$src" -o "$obj" 2>"$BUILD/err.txt"; then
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
	if ! nm "$BUILD/libft.a" 2>/dev/null | grep -q " T ft_$name\$"; then
		printf "${YELLOW}[ -- ]${RESET} ft_%s : pas encore codee\n" "$name"
		skipped=$((skipped + 1))
		continue
	fi
	bin="$BUILD/test_ft_$name"
	if ! cc -Wall -Wextra -Wno-unused-function $SAN -I"$LIBFT" -Itests "$test_c" \
		"$BUILD/libft.a" -Wl,--wrap=malloc -lbsd -o "$bin" 2>"$BUILD/err.txt"; then
		printf "${RED}[ KO ]${RESET} ft_%s : le test ne compile pas (libft.h ?)\n" "$name"
		head -n 15 "$BUILD/err.txt" | sed 's/^/        /'
		failed=$((failed + 1))
		continue
	fi
	output=$(timeout "$TIMEOUT" "$bin" 2>&1)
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
