#!/bin/sh
# run_tests.sh : verifie ton get_next_line (fichiers, header, regles du sujet), le compile avec les sanitizers
# pour plusieurs BUFFER_SIZE, puis lance les tests.
#
#   ./run_tests.sh                       tous les tests, tous les BUFFER_SIZE
#   ./run_tests.sh files pipe            seulement ces tests
#   ./run_tests.sh -b "1 42" [tests]     seulement ces BUFFER_SIZE
#   ./run_tests.sh -v [tests]            detaille : ce que fait chaque test, plus d'erreurs et de trace
#   ./run_tests.sh --ub                  BUFFER_SIZE=0 et negatif (hors sujet)
#   GNL=/chemin ./run_tests.sh           par defaut : le dossier d'ou tu lances le script
#
# Etapes :
#   1. sujet : noms de fichiers (casse comprise), header (compile seul, garde, prototype), compilation avec et sans
#      -D BUFFER_SIZE, fonctions autorisees (read, malloc, free), pas de libft, pas de globale, README, depot
#   2. tes .c sont recompiles ici (build/) avec -Wall -Wextra -Werror et -fsanitize=address,undefined
#   3. chaque test est compile et lance pour chaque BUFFER_SIZE (en parallele) ; le resultat est affiche par test

usage() {
	sed -n '2,16p' "$0" | sed 's/^# \{0,1\}//'
}

VERBOSE=0
UB=0
SIZES="1 2 3 5 10 42 100 1000 9999 10000000"
TESTS="files stdin pipe special errors read_little read_fail malloc_fail big"
wanted=""
while [ $# -gt 0 ]; do
	case "$1" in
	-v | --verbose) VERBOSE=1 ;;
	--ub) UB=1 ;;
	-b)
		[ $# -ge 2 ] || { echo "-b demande une liste : -b \"1 42\""; exit 2; }
		SIZES="$(echo "$2" | tr ',' ' ')"
		shift
		;;
	-h | --help)
		usage
		exit 0
		;;
	-*)
		echo "option inconnue : $1 (voir --help)"
		exit 2
		;;
	*) wanted="$wanted $1" ;;
	esac
	shift
done

TIMEOUT=20
FILES="get_next_line.c get_next_line_utils.c get_next_line.h"
ALLOWED="read malloc free"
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

# Sanitizers : seulement ceux que cette machine sait lier et lancer (sinon repli, avec un avertissement)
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

# Portabilite : Linux (GNU ld) et macOS (ld64 : pas de --wrap, symboles prefixes par _, parfois pas de timeout)
OS="$(uname -s)"
if [ "$OS" = "Darwin" ]; then
	SYM="_"
	# pas de --wrap : malloc/free/read sont renommes dans les .c compiles ici (les tiens et les tests) ; les vrais viennent de
	# tests/real_wrap.c. Les wrappers comptent aussi les blocs jamais liberes : ASan ne detecte pas les fuites sur Mac.
	WRAP="-Dmalloc=__wrap_malloc -Dfree=__wrap_free -Dread=__wrap_read"
	WRAPLD="$BUILD/real_wrap.o"
else
	SYM=""
	WRAP=""
	WRAPLD="-Wl,--wrap=malloc -Wl,--wrap=read"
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

START="$PWD" # le dossier d'ou tu lances le script (ton gnl)
if [ -n "$B42_EVENTS" ]; then # evenements pour b42ui (ui/PROTOCOL.md) : chemin absolu, le script change de dossier
	case "$B42_EVENTS" in /*) ;; *) B42_EVENTS="$PWD/$B42_EVENTS" ;; esac
	export B42_EVENTS
fi
cd "$(dirname "$0")" || exit 1
if [ -z "$GNL" ]; then
	GNL="$START"
	for d in "$START" ../getnextline ../get_next_line ../gnl; do
		[ -f "$d/get_next_line.h" ] && GNL="$d" && break
	done
fi
if [ ! -d "$GNL" ] || { [ ! -f "$GNL/get_next_line.h" ] && [ ! -f "$GNL/get_next_line.c" ]; }; then
	printf "${RED}get_next_line.h / get_next_line.c introuvables dans %s${RESET} (GNL=chemin)\n" "$GNL"
	exit 1
fi
GNL="$(cd "$GNL" && pwd)"

TESTDIR="tests"
GNL_FLAGS="-Wall -Wextra -Werror"
if [ "$UB" = 1 ]; then
	TESTDIR="tests/ub"
	GNL_FLAGS="-Wall -Wextra"
	SIZES="0 -1"
	TESTS="bs_zero"
fi
[ -n "$wanted" ] || wanted="$TESTS"

# ---- petits outils ---------------------------------------------------------------
# evenements pour b42ui : rien n'est ecrit sans B42_EVENTS (une seule commande printf par ligne)
nev_ok=0
nev_ko=0
ev() { [ -n "$B42_EVENTS" ] || return 0; printf "$@" >>"$B42_EVENTS"; }
evc() { printf '%s' "$1" | tr '\t\r\n' '   ' | cut -b 1-160; }
# ev_ko_full <unite> <kind> <ufile> <uline> <aline> <titre|explication>
ev_ko_full() { ev 'ko\t%s\t-\t0\t-\t-\t-\t%s\t%s\t%s\t%s\t%s\n' "$1" "$2" "$3" "$4" "$5" "$(evc "$6")"; }
# ev_ko_unit <unite> <kind> <titre|explication>
ev_ko_unit() { nev_ko=$((nev_ko + 1)); ev_ko_full "$1" "$2" - 0 0 "$3"; }
# ev_units <fonction> : appelle <fonction> <test> <bs> pour chaque unite declaree
ev_units() {
	for _n in $wanted; do
		[ -f "$TESTDIR/test_$_n.c" ] || continue
		for _b in $SIZES; do "$1" "$_n" "$_b"; done
	done
}
ev_no_src() { ev_ko_unit "$1@$2" file "Fichiers|aucun .c a tester (get_next_line.c / get_next_line_utils.c)"; }
ev_no_build() {
	m="$(grep 'error:' "$BUILD/bs_$2/err.txt" 2>/dev/null | head -n 1 | short | tr '|' '/')"
	ev_ko_unit "$1@$2" compile "Compilation|ne compile pas avec -D BUFFER_SIZE=$2 : ${m:-erreur}"
}
ev_abort() { # <fonction par unite> : tout est KO, fin
	ev_units "$1"
	ev 'done\t%d\t%d\t%d\n' "$nev_ok" "$nev_ko" 0
}
ev_fn() { ev 'fn\t%s@%s\n' "$1" "$2"; }
pre=0
pre_ko() {
	printf "${RED}[ !! ]${RESET} %s\n" "$1"
	ev 'pre\tko\t%s\n' "$(evc "$1")"
	pre=$((pre + 1))
}

short() {
	awk -v p="$GNL/" '{ while ((i = index($0, p)) > 0) $0 = substr($0, 1, i - 1) substr($0, i + length(p)); print }'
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
	/^  .*KO.* get_next_line bloque/ { print; inko = 1; next }
	{ inko = 0 }
	/ERROR: (Address|Leak)Sanitizer/ {
		t = $0; sub(/^.*ERROR: /, "", t); sub(/ on (unknown )?address.*$/, "", t); sub(/ \(pc .*$/, "", t)
		emit("sanitizer : " t); frames = 0; testframe = 0
		if (t ~ /Leak/) emit("            (chaque malloc doit avoir son free, y compris quand read ou malloc echoue)")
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
	/AddressSanitizer: stack-overflow/ { emit("            pile epuisee : un buffer de BUFFER_SIZE octets sur la pile ? utilise malloc") ; next }
	/^[ \t]*#[0-9]+ 0x[0-9a-f]+ in / {
		t = $0; sub(/^[ \t]*#[0-9]+ 0x[0-9a-f]+ in /, "", t)
		fn = t; sub(/ .*$/, "", fn)
		loc = t; sub(/^[^ ]+ /, "", loc); if (loc ~ /:[0-9]+:[0-9]+$/) sub(/:[0-9]+$/, "", loc); loc = base(loc)
		if (loc ~ /^test_[a-z_0-9]*\.c:[0-9]+/) {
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

# san_parse <stderr du test> : "kind <TAB> titre|explication <TAB> ufile <TAB> uline <TAB> aline" (rien s'il n'y a pas de sanitizer)
# ufile / uline : 1re ligne de TON code dans la pile de l'erreur (ou de l'allocation pour une fuite), aline : celle de la pile "allocated by"
san_parse() {
	awk -v g="$GNL/" '
	function frame(l,   t, loc, path, rest, a, b) {
		t = l; sub(/^[ \t]*#[0-9]+ 0x[0-9a-f]+ in /, "", t)
		n = split(t, w, " "); loc = w[n]
		if (!match(loc, /\.c:[0-9]+(:[0-9]+)?$/)) return 0
		path = substr(loc, 1, RSTART + 1); rest = substr(loc, RSTART + 3); split(rest, a, ":"); fl = a[1] + 0
		if (index(path, g) == 1) path = substr(path, length(g) + 1)
		else if (path ~ /^\//) return 0
		b = path; sub(/^.*\//, "", b)
		if (b ~ /^(test_|real_wrap)/) return 0
		fp = path
		return 1
	}
	/ERROR: AddressSanitizer: / && !got {
		t = $0; sub(/^.*ERROR: AddressSanitizer: /, "", t); sub(/ (on|at) (address|unknown|0x).*$/, "", t); sub(/ \(pc .*$/, "", t)
		got = 1; ty = t; mode = 1; next
	}
	/ERROR: LeakSanitizer/ && !got { got = 1; ty = "leak"; mode = 0; next }
	/runtime error:/ && !got {
		if (match($0, /[^ ]+\.c:[0-9]+:[0-9]+: runtime error: .*/)) {
			t = substr($0, RSTART, RLENGTH); ty = "ub"; got = 1; mode = 1
			ub = t; sub(/^.*runtime error: /, "", ub)
			loc = t; sub(/: runtime error: .*$/, "", loc)
			if (match(loc, /:[0-9]+:[0-9]+$/)) { l2 = substr(loc, 1, RSTART - 1); u2 = substr(loc, RSTART + 1); sub(/:.*/, "", u2)
				if (index(l2, g) == 1) l2 = substr(l2, length(g) + 1)
				b = l2; sub(/^.*\//, "", b)
				if (l2 !~ /^\// && b !~ /^test_/) { uf = l2; ul = u2 + 0 } }
		}
		next
	}
	/(READ|WRITE) of size/ && mode == 1 && rw == "" { rw = ($1 == "WRITE") ? "ecriture" : "lecture"; sz = $4; next }
	/Direct leak of/ && ty == "leak" { if (seen++) mode = 9; else { mode = 4; bytes = $4 } ; next }
	/Indirect leak of/ { mode = 9; next }
	/freed by thread/ { if (mode == 1 || mode == 3) mode = 2; next }
	/allocated by thread/ { if (mode == 1 || mode == 2) mode = 3; next }
	/^[ \t]*#[0-9]+ 0x[0-9a-f]+ in / {
		if (!frame($0)) next
		if ((mode == 1 || mode == 4) && uf == "") { uf = fp; ul = fl; if (mode == 4) { al = fl; af = fp } }
		else if (mode == 3 && al == 0) { al = fl; af = fp }
		next
	}
	END {
		if (!got) exit
		kind = "sanitizer"
		if (ty == "leak") { title = "LeakSanitizer : fuite memoire"; ex = bytes " octet(s) alloues ici et jamais liberes (chaque malloc doit avoir son free, aussi quand read ou malloc echoue)" }
		else if (ty == "ub") { title = "UBSan : comportement indefini"; ex = ub }
		else {
			title = "AddressSanitizer : " ty
			s = (sz != "") ? sz " octet" (sz + 0 > 1 ? "s" : "") : "des octets"
			if (ty ~ /heap-buffer-overflow/) ex = (rw != "" ? rw : "acces") " de " s " apres la fin du bloc"
			else if (ty ~ /heap-use-after-free/) ex = (rw != "" ? rw : "acces") " de " s " dans un bloc deja libere"
			else if (ty ~ /double-free/) ex = "free() deux fois sur le meme bloc"
			else if (ty ~ /attempting free/) ex = "free() sur un pointeur qui ne vient pas de malloc"
			else if (ty ~ /stack-buffer-overflow/) ex = (rw != "" ? rw : "acces") " de " s " hors d un tableau sur la pile"
			else if (ty ~ /stack-overflow/) { kind = "crash"; title = "Debordement de pile"; ex = "pile epuisee : un buffer de BUFFER_SIZE octets sur la pile ? utilise malloc" }
			else if (ty ~ /SEGV/) { kind = "crash"; title = "Segfault"; ex = "acces a une adresse invalide (pointeur NULL ou perdu)" }
			else ex = "erreur memoire detectee par AddressSanitizer"
		}
		gsub(/\|/, "/", ex)
		printf "%s\t%s|%s\t%s\t%d\t%d\n", kind, title, ex, (uf != "" ? uf : "-"), ul + 0, (af == uf ? al + 0 : 0)
	}' "$1"
}

# couverture de l'appel fautif d'un test a valeur fausse : tester.h, compile avec -DB42_COV_BUILD, remet les compteurs de gcov a
# zero apres chaque verification reussie et les ecrit a la 1re qui rate (B42_COV=1). Ton get_next_line.c est recompile ici avec
# --coverage pour ce BUFFER_SIZE. Seulement avec gcc/clang + gcov, un test a la fois, au plus COV_MAX tests, jamais de sortie
# ni d'effet sur le resultat.
COV_MAX=6
cov_n=0
COV_GCOV=""
COV_CHECKED=""
COV_TESTS=" "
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
# cov_run <test> <bs> : ecrit l'evenement cov de get_next_line.c pour l'unite test@bs (un seul BUFFER_SIZE par test)
cov_run() {
	[ -n "$COV_CHECKED" ] || cov_probe
	[ -n "$COV_GCOV" ] || return 0
	[ "$cov_n" -lt "$COV_MAX" ] || return 0
	case "$COV_TESTS" in *" $1 "*) return 0 ;; esac
	[ -f "$GNL/get_next_line.c" ] || return 0
	COV_TESTS="$COV_TESTS$1 "
	cov_n=$((cov_n + 1))
	cvd="$BUILD/cov/$1@$2"
	rm -rf "$cvd"
	mkdir -p "$cvd" || return 0
	(cd "$cvd" && cc $GNL_FLAGS $SAN $WRAP --coverage -D BUFFER_SIZE="$2" -I"$GNL" -c $SRCS) >/dev/null 2>&1 || return 0
	cc -Wall -Wextra -Wno-unused-function -Wno-unused-result $SAN $WRAP --coverage -DB42_COV_BUILD -D BUFFER_SIZE="$2" -I"$GNL" -Itests \
		"$TESTDIR/test_$1.c" "$cvd"/*.o $WRAPLD -o "$cvd/bin" >/dev/null 2>&1 || return 0
	(
		B42_EVENTS=""
		B42_UNIT="$1@$2"
		B42_COV=1
		export B42_EVENTS B42_UNIT B42_COV
		ulimit -s 8192 2>/dev/null
		run_timeout 3 "$cvd/bin" >/dev/null 2>&1 </dev/null
	)
	[ -f "$cvd/get_next_line.gcda" ] || return 0
	(cd "$cvd" && run_timeout 10 $COV_GCOV -o . "$GNL/get_next_line.c") >/dev/null 2>&1
	[ -f "$cvd/get_next_line.c.gcov" ] || return 0
	cvspec="$(awk -F: '
		{
			c = $1; gsub(/ /, "", c); ln = $2 + 0
			if (ln <= 0 || c == "-") next
			if (c ~ /^#+$/ || c ~ /^=+$/) c = 0
			else if (c ~ /^[0-9]+\*?$/) sub(/\*/, "", c)
			else next
			p = ln "=" c
			if (length(spec) + length(p) + 1 > 900) next
			spec = spec (spec == "" ? "" : ",") p
		}
		END { print spec }' "$cvd/get_next_line.c.gcov")"
	[ -n "$cvspec" ] && ev 'cov\t%s@%s\tget_next_line.c\t%s\n' "$1" "$2" "$cvspec"
	return 0
}

# ev_final_ko <test> <bs> <code> <titre> <dossier du bs> : evenement ko d'une unite (le dernier evenement fait foi)
ev_final_ko() {
	nev_ko=$((nev_ko + 1))
	[ -n "$B42_EVENTS" ] || return 0
	u="$1@$2"
	kof="$5/ko_$1"
	t="$(printf '%s' "$4" | tr '|' '/')"
	case "$3" in
	124) ev_ko_full "$u" timeout - 0 0 "Timeout|get_next_line ne rend pas la main (boucle infinie ? trop lent ?)"; return 0 ;;
	1)
		if [ -s "$kof" ]; then cat "$kof" >>"$B42_EVENTS"; else ev_ko_full "$u" value - 0 0 "Verification|$t"; fi
		[ -s "$kof" ] && cov_run "$1" "$2"
		return 0
		;;
	42)
		san="$(san_parse "$5/err_$1.txt")"
		if [ -n "$san" ]; then
			IFS="$(printf '\t')" read -r sk sm suf sul sal <<EOF
$san
EOF
			[ "$suf" = "-" ] && [ "$sk" = sanitizer ] && sk=crash
			ev_ko_full "$u" "$sk" "$suf" "$sul" "$sal" "$sm"
			return 0
		fi
		if [ -s "$kof" ]; then cat "$kof" >>"$B42_EVENTS"; else ev_ko_full "$u" crash - 0 0 "Sanitizer|$t"; fi
		return 0
		;;
	134 | 6) ev_ko_full "$u" crash - 0 0 "Abort|$t" ;;
	138 | 139 | 10 | 11) ev_ko_full "$u" crash - 0 0 "Segfault|$t" ;;
	*) ev_ko_full "$u" crash - 0 0 "Plantage|$t" ;;
	esac
}

# lev + norm : noms de fichiers proches (ex. get_next_line_util.c)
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
			if (f !~ /\.(c|C|h|H)$/) continue
			best = ""; bd = 99
			for (i = 1; i <= nm; i++) {
				e = missing[i]
				if ((e ~ /\.c$/) != (f ~ /\.[cC]$/)) continue
				dd = lev(norm(f), norm(e))
				if (dd < bd) { bd = dd; best = e }
			}
			if (best != "" && bd <= 3) print "SIMILAR\t" f "\t" best
		}
	}' "$1" "$2"
}

if [ -n "$B42_EVENTS" ]; then # le fichier d'evenements peut etre dans build/ : on le garde
	for e in "$BUILD"/* "$BUILD"/.[!.]*; do
		[ -e "$e" ] || continue
		[ "$PWD/$e" = "$B42_EVENTS" ] || rm -rf "$e"
	done
else
	rm -rf "$BUILD"
fi
mkdir -p "$BUILD/plain" "$BUILD/err"
if [ -n "$B42_EVENTS" ]; then
	(: >"$B42_EVENTS") 2>/dev/null || { printf "B42_EVENTS : impossible d'ecrire %s, pas d'evenements\n" "$B42_EVENTS" >&2; B42_EVENTS=""; export B42_EVENTS; }
fi
if [ -n "$B42_EVENTS" ]; then
	case "$GNL" in "$HOME"/*) disp="~${GNL#"$HOME"}" ;; *) disp="$GNL" ;; esac
	ev 'hello\tgnl\t%s\t%s\t%s\t%s\n' "$(evc "$disp")" "${KINDS:--}" "$GNL" "$PWD"
	ev 'group\ttests\n'
	ev_units ev_fn
	ev 'layout\tmatrix%s\n' "$(printf '\t%s' $SIZES)"
	ev 'phase\tverification du sujet\n'
fi
printf "get_next_line_test  %s  ${DIM}(sanitizers : %s)${RESET}\n" "$GNL" "${KINDS:-aucun}"

# ---- 1. le sujet -----------------------------------------------------------------
if [ "$UB" = 0 ]; then
	for f in $FILES; do echo "$f"; done >"$BUILD/expected.txt"
	ls -1A "$GNL" >"$BUILD/dir.txt"
	names_check "$BUILD/expected.txt" "$BUILD/dir.txt" >"$BUILD/names.txt"
	while IFS="$(printf '\t')" read -r kind a b; do
		case "$kind" in
		MISSING) pre_ko "$a : absent a la racine de $GNL" ;;
		CASE) pre_ko "$a : mauvaise casse, doit s'appeler $b (marche sur Mac, casse sur Linux / PC de 42)" ;;
		SIMILAR) pre_ko "$a : ressemble a $b (absent) : mauvais nom de fichier ?" ;;
		esac
	done <"$BUILD/names.txt"
fi

SRCS=""
for f in $FILES; do
	case "$f" in *.c) [ -f "$GNL/$f" ] && SRCS="$SRCS $GNL/$f" ;; esac
done
# un fichier mal nomme (casse, faute) est quand meme compile, pour que les tests puissent tourner (l'erreur de nom est signalee plus haut)
if [ -f "$BUILD/names.txt" ]; then
	for f in $(awk -F'\t' '($1 == "SIMILAR" || $1 == "CASE") && $2 ~ /\.[cC]$/ { print $2 }' "$BUILD/names.txt"); do
		SRCS="$SRCS $GNL/$f"
	done
fi
if [ -z "$SRCS" ]; then
	printf "${RED}Aucun .c a tester (get_next_line.c / get_next_line_utils.c)${RESET}\n"
	ev_abort ev_no_src
	exit 1
fi

if [ "$UB" = 0 ]; then
	hdr_ok=0
	if [ -f "$GNL/get_next_line.h" ]; then
		hdr_ok=1
		printf '#include "get_next_line.h"\nint main(void) { return 0; }\n' >"$BUILD/hdr1.c"
		printf '#include "get_next_line.h"\n#include "get_next_line.h"\nint main(void) { return 0; }\n' >"$BUILD/hdr2.c"
		if ! cc -fsyntax-only -I"$GNL" "$BUILD/hdr1.c" 2>"$BUILD/err/hdr1.txt"; then
			hdr_ok=0
			pre_ko "get_next_line.h : ne compile pas tout seul (il doit inclure ce dont il a besoin : stddef.h pour size_t...)"
			show_errors "$BUILD/err/hdr1.txt" 3
		elif ! cc -fsyntax-only -I"$GNL" "$BUILD/hdr2.c" 2>"$BUILD/err/hdr2.txt"; then
			pre_ko "get_next_line.h : inclus 2 fois il ne compile plus (garde d'inclusion #ifndef / #define / #endif manquante)"
			show_errors "$BUILD/err/hdr2.txt" 2
		fi
		if [ "$hdr_ok" = 1 ]; then
			if ! grep -v '^[[:space:]]*\(/\*\|\*\)' "$GNL/get_next_line.h" | grep -q 'get_next_line[[:space:]]*('; then
				pre_ko "get_next_line.h : le prototype de get_next_line manque (attendu : char *get_next_line(int fd);)"
			else
				printf '#include "get_next_line.h"\nint main(void)\n{\n\treturn (!__builtin_types_compatible_p(__typeof__(get_next_line), char *(int)));\n}\n' >"$BUILD/proto.c"
				if cc -w -I"$GNL" "$BUILD/proto.c" -o "$BUILD/proto" 2>/dev/null && ! "$BUILD/proto"; then
					found=$(grep -v '^[[:space:]]*\(/\*\|\*\)' "$GNL/get_next_line.h" | grep 'get_next_line[[:space:]]*(' | head -n 1 | tr -s ' \t' '  ' | sed 's/^ //')
					pre_ko "get_next_line.h : prototype different du sujet : attendu  char *get_next_line(int), trouve  $found"
				fi
			fi
		fi
	fi

	# sans -D BUFFER_SIZE, puis avec : les deux doivent compiler sans warning
	mkdir -p "$BUILD/nobs" "$BUILD/plain"
	if ! (cd "$BUILD/nobs" && cc -Wall -Wextra -Werror -I"$GNL" -c $SRCS 2>"../err/nobs.txt"); then
		pre_ko "ne compile pas sans -D BUFFER_SIZE (valeur par defaut dans le .h avec #ifndef BUFFER_SIZE ?)"
		show_errors "$BUILD/err/nobs.txt" 3
	fi
	if (cd "$BUILD/plain" && cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 -I"$GNL" -c $SRCS 2>"../err/plain.txt"); then
		# fonctions externes : seulement read, malloc, free
		nm -u "$BUILD"/plain/*.o 2>/dev/null | awk 'NF >= 1 && $NF !~ /:$/ { print $NF }' | sed "s/^$SYM//" | sort -u >"$BUILD/undef.txt"
		nm "$BUILD"/plain/*.o 2>/dev/null | awk '$2 == "T" { print $3 }' | sed "s/^$SYM//" | sort -u >"$BUILD/defd.txt"
		bad=""
		for s in $(cat "$BUILD/undef.txt"); do
			case " $ALLOWED " in *" $s "*) continue ;; esac
			case "$s" in _stack_chk* | __stack_chk* | stack_chk*) continue ;; esac
			grep -qx "$s" "$BUILD/defd.txt" && continue
			bad="$bad $s"
		done
		if [ -n "$bad" ]; then
			extra=""
			case "$bad" in *lseek*) extra=" (lseek est interdit)" ;; esac
			pre_ko "fonction(s) interdite(s) :$bad$extra : seulement $ALLOWED sont autorisees"
		fi
		# variables globales : donnees non locales a une fonction ('.' dans le nom = static dans une fonction, autorisee)
		glob=$(nm "$BUILD"/plain/*.o 2>/dev/null | awk '$2 ~ /^[BbDdCc]$/ { n = $3; sub(/^_/, "", n); if (n !~ /\./ && n !~ /^(ltmp|l_|L_|L)/) printf "%s ", n }')
		[ -z "$glob" ] || pre_ko "variable(s) globale(s) interdite(s) : $glob(une static DANS la fonction est autorisee)"
	else
		pre_ko "ne compile pas avec -Wall -Wextra -Werror -D BUFFER_SIZE=42"
		show_errors "$BUILD/err/plain.txt" 4
	fi
	# libft interdite
	if grep -qE '#[[:space:]]*include[[:space:]]*"[^"]*libft' "$GNL"/*.c "$GNL"/*.h 2>/dev/null || [ -d "$GNL/libft" ]; then
		pre_ko "la libft est interdite dans ce projet (include \"libft.h\" ou dossier libft/ trouve)"
	fi
	# depot : fichiers hors sujet versionnes
	if git -C "$GNL" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
		extra=$(git -C "$GNL" ls-files . | grep -v -E '^(get_next_line(_utils)?(_bonus)?\.[ch]|get_next_line_bonus_utils\.c|get_next_line_bonus\.h|README\.md|\.gitignore)$' | tr '\n' ' ')
		[ -z "$extra" ] || pre_ko "fichiers versionnes hors sujet (seuls get_next_line.c, get_next_line_utils.c, get_next_line.h, README.md) : $extra"
	fi
	# README
	if [ ! -f "$GNL/README.md" ]; then
		pre_ko "README.md absent (obligatoire a la racine)"
	else
		first=$(head -n 1 "$GNL/README.md")
		case "$first" in
		'*This activity has been created as part of the 42 curriculum by '*'*' | '_This activity has been created as part of the 42 curriculum by '*'_') ;;
		*) pre_ko "README.md : la 1re ligne doit etre en italique : *This activity has been created as part of the 42 curriculum by <login>.*" ;;
		esac
		for sec in Description Instructions Resources; do
			grep -Eqi "^#+[[:space:]]*$sec" "$GNL/README.md" || pre_ko "README.md : section \"$sec\" absente"
		done
		grep -Eqi 'algorithm|algorithme' "$GNL/README.md" || pre_ko "README.md : l'explication et la justification de l'algorithme manquent (obligatoire pour gnl)"
	fi
	[ "$pre" -eq 0 ] && printf "${GREEN}[ OK ]${RESET} sujet : fichiers, header, compile avec et sans BUFFER_SIZE, read/malloc/free seulement, pas de globale ni de libft, README\n"
	[ "$pre" -eq 0 ] && ev 'pre\tok\t%s\n' "sujet : fichiers, header, compile avec et sans BUFFER_SIZE, read/malloc/free seulement, pas de globale ni de libft, README"
fi
echo

# ---- 2. un build par BUFFER_SIZE, puis tous les tests, en parallele ---------------
[ "$OS" = "Darwin" ] && cc -c tests/real_wrap.c -o "$BUILD/real_wrap.o"
export SAN WRAP WRAPLD GNL GNL_FLAGS SRCS BUILD TESTDIR TIMEOUT
ev 'phase\tcompilation de ton gnl pour chaque BUFFER_SIZE\n'
cat >"$BUILD/bs_one.sh" <<'EOF'
#!/bin/sh
bs="$1"
dir="$BUILD/bs_$bs"
mkdir -p "$dir"
if (cd "$dir" && cc $GNL_FLAGS $SAN $WRAP -D BUFFER_SIZE="$bs" -I"$GNL" -c $SRCS 2>err.txt); then
	: >"$dir/ok"
fi
EOF
printf '%s\n' $SIZES | xargs -n 1 -P "$JOBS" sh "$BUILD/bs_one.sh"
ev 'phase\ttests (%s x %s BUFFER_SIZE)\n' "$(echo $wanted | wc -w | tr -d ' ')" "$(echo $SIZES | wc -w | tr -d ' ')"

cat >"$BUILD/test_one.sh" <<'EOF'
#!/bin/sh
bs="$1"
name="$2"
dir="$BUILD/bs_$bs"
test_c="$TESTDIR/test_$name.c"
[ -f "$dir/ok" ] || exit 0
[ -f "$test_c" ] || exit 0
if [ -n "$B42_EVENTS" ]; then
	printf 'start\t%s@%s\n' "$name" "$bs" >>"$B42_EVENTS"
	export B42_UNIT="$name@$bs" B42_KOFILE="$dir/ko_$name"
fi
bin="$dir/test_$name"
if cc -Wall -Wextra -Wno-unused-function -Wno-unused-result $SAN $WRAP -D BUFFER_SIZE="$bs" -I"$GNL" -Itests \
	"$test_c" "$dir"/*.o $WRAPLD -o "$bin" 2>"$dir/cc_$name.txt"; then
	echo 0 >"$dir/cc_$name"
	if command -v timeout >/dev/null 2>&1; then T=timeout; elif command -v gtimeout >/dev/null 2>&1; then T=gtimeout; else T=""; fi
	# pile limitee a 8 Mo comme sur les postes de 42 : un buffer de BUFFER_SIZE octets sur la pile plante avec 10000000
	if [ -n "$T" ]; then
		(ulimit -s 8192 2>/dev/null; "$T" "$TIMEOUT" "$bin" >"$dir/out_$name.txt" 2>"$dir/err_$name.txt" </dev/null)
	else
		(ulimit -s 8192 2>/dev/null; perl -e '$s = shift; $p = fork(); if (!$p) { exec @ARGV or exit 127 } $SIG{ALRM} = sub { kill 9, $p; waitpid $p, 0; exit 124 }; alarm $s; waitpid $p, 0; exit($? & 127 ? 128 + ($? & 127) : $? >> 8)' "$TIMEOUT" "$bin" >"$dir/out_$name.txt" 2>"$dir/err_$name.txt" </dev/null)
	fi
	rc=$?
	echo $rc >"$dir/code_$name"
	if [ -n "$B42_EVENTS" ]; then
		n=$(tail -n 1 "$dir/out_$name.txt" 2>/dev/null | sed 's/^.*\///')
		case "$n" in '' | *[!0-9]*) n=0 ;; esac
		printf 'fin\t%s@%s\t%d\t%d\n' "$name" "$bs" "$rc" "$n" >>"$B42_EVENTS"
	fi
else
	echo 1 >"$dir/cc_$name"
fi
EOF
for name in $wanted; do
	[ -f "$TESTDIR/test_$name.c" ] || continue
	for bs in $SIZES; do printf '%s %s\n' "$bs" "$name"; done
done | xargs -n 2 -P "$JOBS" sh "$BUILD/test_one.sh"

# un BUFFER_SIZE qui ne compile pas : une seule fois (par erreur identique), pas une fois par test
badbs=""
: >"$BUILD/badgroups.txt"
for bs in $SIZES; do
	if [ ! -f "$BUILD/bs_$bs/ok" ]; then
		badbs="$badbs $bs"
		key=$(grep 'error:' "$BUILD/bs_$bs/err.txt" | head -n 1 | short)
		printf '%s\t%s\n' "${key:-erreur}" "$bs" >>"$BUILD/badgroups.txt"
	fi
done
if [ -n "$badbs" ]; then
	awk -F'\t' '{ if (!($1 in seen)) { seen[$1] = 1; order[++n] = $1; first[$1] = $2 } list[$1] = list[$1] " " $2 }
		END { for (i = 1; i <= n; i++) print first[order[i]] "\t" list[order[i]] }' "$BUILD/badgroups.txt" >"$BUILD/badgroups2.txt"
	while IFS="$(printf '\t')" read -r first list; do
		pre_ko "ne compile pas avec -D BUFFER_SIZE =$list (-Wall -Wextra -Werror)"
		show_errors "$BUILD/bs_$first/err.txt" 3
	done <"$BUILD/badgroups2.txt"
fi
if [ "$(echo $badbs | wc -w | tr -d ' ')" -eq "$(echo $SIZES | wc -w | tr -d ' ')" ]; then
	echo
	printf "${RED}Aucun test lance : ton get_next_line ne compile avec aucun BUFFER_SIZE${RESET}\n"
	ev_abort ev_no_build
	exit 1
fi

# ---- 3. affichage par test -----------------------------------------------------
passed=0
failed=0
ko_list=""
detailed=0
nsizes=$(echo $SIZES | wc -w | tr -d ' ')
for name in $wanted; do
	test_c="$TESTDIR/test_$name.c"
	if [ ! -f "$test_c" ]; then
		printf "${RED}[ ?? ]${RESET} %s : test inconnu (pas de %s)\n" "$name" "$test_c"
		continue
	fi
	rows="$BUILD/rows_$name.txt"
	: >"$rows"
	total=0
	nok=0
	for bs in $SIZES; do
		dir="$BUILD/bs_$bs"
		if [ ! -f "$dir/ok" ]; then
			printf '%s\tKO\tne compile pas avec ce BUFFER_SIZE\t\n' "$bs" >>"$rows"
			ev_no_build "$name" "$bs"
			continue
		fi
		if [ "$(cat "$dir/cc_$name" 2>/dev/null)" != 0 ]; then
			undef=$(awk '
				/undefined reference to/ { s = substr($0, index($0, "undefined reference to") + 22); if (match(s, /[A-Za-z_][A-Za-z0-9_]*/)) print substr(s, RSTART, RLENGTH) }
				/^ *".*", referenced from/ { s = $0; sub(/^ *"/, "", s); sub(/", referenced from.*$/, "", s); print s }' \
				"$dir/cc_$name.txt" | sed "s/^$SYM//" | sort -u | tr '\n' ' ')
			if [ -n "$undef" ]; then
				printf '%s\tKO\tsymbole(s) non defini(s) : %s(un .c n est pas compile : nom de fichier ?)\t\n' "$bs" "$undef" >>"$rows"
				ev_ko_unit "$name@$bs" file "Fichiers|symbole(s) non defini(s) : $undef(un .c n est pas compile : nom de fichier ?)"
			elif grep -q 'duplicate symbol\|multiple definition' "$dir/cc_$name.txt"; then
				printf '%s\tKO\tsymbole defini 2 fois (un main() dans ton gnl ?)\t\n' "$bs" >>"$rows"
				ev_ko_unit "$name@$bs" compile "Compilation|symbole defini 2 fois (un main() dans ton gnl ?)"
			else
				printf '%s\tKO\tle test ne compile pas (get_next_line.h ?)\t\n' "$bs" >>"$rows"
				ev_ko_unit "$name@$bs" compile "Compilation|le test ne compile pas (get_next_line.h ?)"
			fi
			continue
		fi
		code="$(cat "$dir/code_$name")"
		if [ "$code" = 124 ]; then
			# timeout : la machine etait peut-etre chargee par les autres tests, on relance celui-la seul
			(ulimit -s 8192 2>/dev/null; run_timeout "$TIMEOUT" "$dir/test_$name" >"$dir/out_$name.txt" 2>"$dir/err_$name.txt" </dev/null)
			code=$?
		fi
		counts="$(tail -n 1 "$dir/out_$name.txt" 2>/dev/null)"
		case "$code" in
		0)
			printf '%s\tOK\t\t%s\n' "$bs" "$counts" >>"$rows"
			nev_ok=$((nev_ok + 1)); n="${counts#*/}"; case "$n" in '' | *[!0-9]*) n=0 ;; esac; ev 'ok\t%s@%s\t%d\n' "$name" "$bs" "$n"
			nok=$((nok + 1))
			total=$((total + ${counts#*/}))
			continue
			;;
		1) head="des verifications echouent" ;;
		42) head="erreur memoire / fuite (sanitizer)" ;;
		124) head="timeout (boucle infinie, ou trop lent ?)" ;;
		134 | 6) head="abort (free invalide ?)" ;;
		138 | 139 | 10 | 11) head="segfault (buffer de BUFFER_SIZE sur la pile ?)" ;;
		*) head="plantage (code $code)" ;;
		esac
		if grep -q 'stack-overflow' "$dir/err_$name.txt" 2>/dev/null; then
			head="debordement de pile (un buffer de BUFFER_SIZE octets sur la pile ? utilise malloc)"
		fi
		printf '%s\tKO\t%s\t%s\n' "$bs" "$head" "$counts" >>"$rows"
		ev_final_ko "$name" "$bs" "$code" "$head" "$dir"
	done
	if [ "$nok" -eq "$nsizes" ]; then
		printf "${GREEN}[ OK ]${RESET} %-12s %d BUFFER_SIZE, %d verifications\n" "$name" "$nsizes" "$total"
		passed=$((passed + 1))
		if [ "$VERBOSE" = 1 ]; then
			describe "$test_c" | while IFS= read -r l; do printf "        ${DIM}%s${RESET}\n" "$l"; done
		fi
		continue
	fi
	failed=$((failed + 1))
	ko_list="$ko_list $name"
	oksizes=$(awk -F'\t' '$2 == "OK" { printf " %s", $1 }' "$rows")
	awk -F'\t' '$2 == "KO" { if (!($3 in seen)) { seen[$3] = 1; order[++n] = $3; first[$3] = $1 } list[$3] = list[$3] " " $1 }
		END { for (i = 1; i <= n; i++) print order[i] "\t" first[order[i]] "\t" list[order[i]] }' "$rows" >"$BUILD/groups_$name.txt"
	while IFS="$(printf '\t')" read -r head first list; do
		printf "${RED}[ KO ]${RESET} %-12s %s  ${DIM}BUFFER_SIZE =%s${RESET}\n" "$name" "$head" "$list"
		detailed=$((detailed + 1))
		[ "$detailed" -le "$MAX_DETAIL" ] || continue
		dir="$BUILD/bs_$first"
		if [ "$(cat "$dir/cc_$name" 2>/dev/null)" != 0 ] && [ -f "$dir/ok" ]; then
			show_errors "$dir/cc_$name.txt" 3
			continue
		fi
		[ -f "$dir/ok" ] || continue
		printf "        ${DIM}%s${RESET}\n" "$(describe "$test_c" | head -n 1)"
		body="$(decorate "$dir/err_$name.txt" "$test_c")"
		if [ -z "$body" ]; then
			body="$(head -n 8 "$dir/err_$name.txt" | cut -c 1-160)"
		fi
		printf '        avec BUFFER_SIZE=%s :\n' "$first"
		printf '%s\n' "$body" | sed '/^[[:space:]]*$/d; s/^/        /'
	done <"$BUILD/groups_$name.txt"
	[ -n "$oksizes" ] && printf "        ${DIM}OK pour BUFFER_SIZE =%s${RESET}\n" "$oksizes"
done

# ---- 4. bilan ------------------------------------------------------------------
ev 'done\t%d\t%d\t%d\n' "$nev_ok" "$nev_ko" 0
echo
printf "${GREEN}%d test(s) OK${RESET}, ${RED}%d KO${RESET}  ${DIM}(%d BUFFER_SIZE)${RESET}\n" "$passed" "$failed" "$nsizes"
if [ "$pre" -gt 0 ]; then
	printf "${RED}%d probleme(s) du sujet / de fichiers${RESET} (voir en haut)\n" "$pre"
fi
if [ -n "$ko_list" ]; then
	printf "A revoir :%s\n" "$ko_list"
	printf "${DIM}relancer avec le detail : ./run_tests.sh -v%s${RESET}\n" "$(echo $ko_list | cut -d' ' -f1-3 | sed 's/^/ /')"
fi
[ "$failed" -eq 0 ] && [ "$pre" -eq 0 ]
