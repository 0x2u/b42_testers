#!/bin/sh
# run_tests.sh : verifie les regles du sujet, puis compile ton get_next_line
# avec les sanitizers pour plusieurs BUFFER_SIZE et lance les tests.
#
#   ./run_tests.sh                       tous les tests, tous les BUFFER_SIZE
#   ./run_tests.sh files pipe            seulement ces tests
#   ./run_tests.sh -b "1 42" [tests]     seulement ces BUFFER_SIZE
#   ./run_tests.sh --ub                  BUFFER_SIZE=0 et negatif (hors sujet)
#   GNL=/chemin ./run_tests.sh           par defaut : le dossier d'ou tu lances le script
#
# Tes .c sont recompiles ici (build/) avec -fsanitize=address : debordements,
# fuites, double free sont detectes meme si les lignes sont bonnes.

BUILD="build"
TIMEOUT=20
SIZES="1 2 3 5 10 42 100 1000 9999 10000000"
TESTS="files stdin pipe errors read_little read_fail malloc_fail"
FILES="get_next_line.c get_next_line_utils.c get_next_line.h"
ALLOWED="read malloc free"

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
	SAN="$SAN -fsanitize=address -fno-sanitize-recover=all"
else
	printf "${YELLOW}ASan indisponible ici : tests sans sanitizer, erreurs memoire non detectees${RESET}\n"
fi
export ASAN_OPTIONS="allocator_may_return_null=1:exitcode=42"
export LSAN_OPTIONS="exitcode=42"

START="$PWD" # le dossier d'ou tu lances le script (ton gnl)
cd "$(dirname "$0")" || exit 1
if [ -z "$GNL" ]; then
	GNL="$START"
	for d in "$START" ../getnextline ../get_next_line ../gnl; do
		[ -f "$d/get_next_line.h" ] && GNL="$d" && break
	done
fi
if [ ! -f "$GNL/get_next_line.h" ]; then
	printf "${RED}get_next_line.h introuvable dans %s${RESET} (GNL=chemin)\n" "$GNL"
	exit 1
fi
GNL="$(cd "$GNL" && pwd)"

TESTDIR="tests"
GNL_FLAGS="-Wall -Wextra -Werror"
if [ "$1" = "--ub" ]; then
	TESTDIR="tests/ub"
	GNL_FLAGS="-Wall -Wextra"
	SIZES="0 -1"
	TESTS="bs_zero"
	shift
fi
if [ "$1" = "-b" ]; then
	SIZES="$2"
	shift 2
fi
[ $# -gt 0 ] && TESTS="$*"

ok() { printf "${GREEN}[ OK ]${RESET} %s\n" "$1"; }
ko() { printf "${RED}[ KO ]${RESET} %s\n" "$1"; rules=$((rules + 1)); }

rm -rf "$BUILD"
mkdir -p "$BUILD"

# ---- 1. les regles du sujet ----------------------------------------------------
echo "Sujet"
rules=0
srcs=""
for f in $FILES; do
	if [ -f "$GNL/$f" ]; then
		case "$f" in *.c) srcs="$srcs $GNL/$f" ;; esac
	else
		ko "$f manquant a la racine"
	fi
done
[ -n "$srcs" ] || exit 1
if grep -q "get_next_line[[:space:]]*(" "$GNL/get_next_line.h"; then
	ok "get_next_line.h contient le prototype"
else
	ko "get_next_line.h ne contient pas le prototype de get_next_line"
fi

# sans -D BUFFER_SIZE, puis avec : les deux doivent compiler sans warning
mkdir -p "$BUILD/nobs"
if (cd "$BUILD/nobs" && cc -Wall -Wextra -Werror -I"$GNL" -c $srcs 2>"../err.txt"); then
	ok "compile sans -D BUFFER_SIZE"
else
	ko "ne compile pas sans -D BUFFER_SIZE (valeur par defaut avec #ifndef ?)"
	sed 's/^/        /' "$BUILD/err.txt" | head -n 15
fi
mkdir -p "$BUILD/plain"
if (cd "$BUILD/plain" && cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 -I"$GNL" \
	-c $srcs 2>"../err.txt"); then
	ok "compile avec -Wall -Wextra -Werror -D BUFFER_SIZE=42"
	# fonctions externes : seulement read, malloc, free
	bad=$(nm -u "$BUILD"/plain/*.o | awk 'NF == 2 {print $2}' | sort -u | while read -r s; do
		case " $ALLOWED __stack_chk_fail " in *" $s "*) continue ;; esac
		nm "$BUILD"/plain/*.o | grep -q " T $s\$" || echo "$s"
	done | tr '\n' ' ')
	if [ -z "$bad" ]; then
		ok "fonctions externes : seulement $ALLOWED"
	else
		ko "fonctions interdites : $bad(autorisees : $ALLOWED)"
	fi
	# variables globales : symboles de donnees sans '.' (les static locales
	# a une fonction s'appellent nom.0 dans nm et sont autorisees)
	glob=$(nm "$BUILD"/plain/*.o | awk '$2 ~ /^[BbDdCcGgSs]$/ && $3 !~ /\./ {print $3}' \
		| sort -u | tr '\n' ' ')
	if [ -z "$glob" ]; then
		ok "pas de variable globale"
	else
		ko "variables globales interdites : $glob"
	fi
else
	ko "ne compile pas avec -Wall -Wextra -Werror -D BUFFER_SIZE=42"
	sed 's/^/        /' "$BUILD/err.txt" | head -n 15
fi
echo

# ---- 2. pour chaque BUFFER_SIZE : compilation + tests ------------------------
passed=0
failed=0
for bs in $SIZES; do
	printf "BUFFER_SIZE=%s\n" "$bs"
	dir="$BUILD/bs_$bs"
	mkdir -p "$dir"
	if ! (cd "$dir" && cc $GNL_FLAGS $SAN -D BUFFER_SIZE="$bs" \
		-I"$GNL" -c $srcs 2>err.txt); then
		printf "${RED}[ KO ]${RESET} ne compile pas avec -D BUFFER_SIZE=%s\n" "$bs"
		sed 's/^/        /' "$dir/err.txt" | head -n 15
		failed=$((failed + 1))
		echo
		continue
	fi
	for name in $TESTS; do
		test_c="$TESTDIR/test_$name.c"
		if [ ! -f "$test_c" ]; then
			printf "${RED}[ ?? ]${RESET} %s : pas de test (%s)\n" "$name" "$test_c"
			continue
		fi
		bin="$dir/test_$name"
		if ! cc -Wall -Wextra -Wno-unused-function -Wno-unused-result $SAN \
			-D BUFFER_SIZE="$bs" -I"$GNL" -Itests "$test_c" "$dir"/*.o \
			-Wl,--wrap=malloc -Wl,--wrap=read -o "$bin" 2>"$dir/err.txt"; then
			printf "${RED}[ KO ]${RESET} %s : le test ne compile pas\n" "$name"
			head -n 15 "$dir/err.txt" | sed 's/^/        /'
			failed=$((failed + 1))
			continue
		fi
		# pile limitee a 8 Mo comme sur les postes de 42 : un buffer de
		# BUFFER_SIZE octets sur la pile plante avec 10000000
		output=$(ulimit -s 8192 2>/dev/null; timeout "$TIMEOUT" "$bin" 2>&1 </dev/null)
		code=$?
		case "$code" in
		0)
			printf "${GREEN}[ OK ]${RESET} %-12s %s\n" "$name" "$(printf "%s" "$output" | tail -n 1)"
			passed=$((passed + 1))
			continue
			;;
		1) reason="des verifications echouent" ;;
		42) reason="erreur memoire / fuite (sanitizer)" ;;
		124) reason="timeout (boucle infinie, ou trop lent ?)" ;;
		139) reason="segfault (buffer de BUFFER_SIZE sur la pile ?)" ;;
		*) reason="plantage (code $code)" ;;
		esac
		case "$output" in *stack-overflow*)
			reason="debordement de pile (un buffer de BUFFER_SIZE octets sur la pile ? utilise malloc)" ;;
		esac
		printf "${RED}[ KO ]${RESET} %s : %s\n" "$name" "$reason"
		printf "%s\n" "$output" | head -n 30 | sed 's/^/        /'
		failed=$((failed + 1))
	done
	echo
done

# ---- 3. bilan ------------------------------------------------------------------
printf "${GREEN}%d OK${RESET}, ${RED}%d KO${RESET}" "$passed" "$failed"
[ "$rules" -gt 0 ] && printf ", ${YELLOW}%d regle(s) du sujet non respectee(s)${RESET}" "$rules"
echo
[ "$failed" -eq 0 ] && [ "$rules" -eq 0 ]
