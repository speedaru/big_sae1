#!/usr/bin/env bash
# Black-box checks of the 6 SAE executables against docs/l1/subject/interfaceMoteur.pdf.
# Usage: tests/sae_checks.sh [bin_dir]   (default: bin, built with the professor's Makefile)
# Every executable runs in an empty temp directory, so stray files (logs...) are detected.
# stdout, stderr and the exit code are checked for each case. Exit status: 0 if all checks pass.

export LC_ALL=C

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="$(cd "${1:-$ROOT/bin}" && pwd)" || exit 2
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
INPUTS="$WORK/inputs"
RUNDIR="$WORK/run"
mkdir -p "$INPUTS" "$RUNDIR"

PASS=0
FAIL=0

ok()   { PASS=$((PASS + 1)); printf '  ok    %s\n' "$1"; }
bad()  { FAIL=$((FAIL + 1)); printf '  FAIL  %s\n' "$1"; [ -n "${2:-}" ] && printf '        %s\n' "$2"; }

# run NAME ARGS...  -> RC, OUT (stdout text), ERR (stderr text), and OUT_FILE
run() {
    local exe="$BIN/$1"
    shift
    OUT_FILE="$WORK/stdout"
    ( cd "$RUNDIR" && "$exe" "$@" >"$OUT_FILE" 2>"$WORK/stderr" )
    RC=$?
    OUT="$(cat "$OUT_FILE")"
    ERR="$(cat "$WORK/stderr")"
    STRAY="$(ls -A "$RUNDIR")"
}

# expect_rc LABEL EXPECTED
expect_rc() {
    if [ "$RC" = "$2" ]; then ok "$1: exit code $2"; else bad "$1: exit code" "expected $2, got $RC"; fi
}

# expect_out LABEL EXPECTED_STDOUT
expect_out() {
    if [ "$OUT" = "$2" ]; then ok "$1: stdout"; else bad "$1: stdout" "expected '$2', got '$OUT'"; fi
}

expect_silent() {
    if [ -z "$OUT" ] && [ -z "$ERR" ]; then ok "$1: no output"; else bad "$1: no output" "stdout='$OUT' stderr='$ERR'"; fi
}

expect_clean() {
    local label="$1"
    [ -z "$ERR" ] && ok "$label: stderr empty" || bad "$label: stderr empty" "stderr='$ERR'"
    [ -z "$STRAY" ] && ok "$label: no file created" || bad "$label: no file created" "found: $STRAY"
}

# anomalies must use 254 / 255 (interfaceMoteur.pdf)
expect_anomaly() {
    if [ "$RC" = 254 ] || [ "$RC" = 255 ]; then ok "$1: anomaly exit code ($RC)"; else bad "$1: anomaly exit code" "expected 254 or 255, got $RC"; fi
    [ -z "$OUT" ] && ok "$1: nothing on stdout" || bad "$1: nothing on stdout" "stdout='$OUT'"
}

sorted_words() { printf '%s\n' $1 | sort | tr '\n' ' '; }

# ---------------------------------------------------------------- inputs

GRID="G A I R R U V E QU E O T A S M J" # example of the subject

# the subject's frequency file format: letters and pairs, "B5" without space, positive integers
cat >"$INPUTS/frequences.txt" <<'EOF'
A 36
B5
C 24
E 60
G 15
I 40
J 3
M 20
O 30
P 15
QU 26
R 37
S 30
T 35
U 20
V 10
EOF
printf 'QU 5\n' >"$INPUTS/only_qu.txt"

# the subject's .txt format: comments, leading space ignored, not sorted, CRLF
{
    printf 'OUI\r\n'
    printf 'OU\r\n'
    printf 'VIE\r\n'
    printf 'VIRE\r\n'
    printf 'QUE\r\n'
    printf 'EVE\r\n'
    printf 'VIVE\r\n'
    printf 'TOIT\r\n'
    printf ' ZZZ\r\n'
    printf 'AALENIENNE (éventuel commentaire ici)\r\n'
    printf 'ABACA ## un autre commentaire\r\n'
    printf 'AAS 3\r\n'
    printf 'BONJOUR\r\n'
    printf 'AA\r\n'
} >"$INPUTS/dico.txt"
sed 's/\r$//' "$INPUTS/dico.txt" >"$INPUTS/dico_lf.txt"
WORDS_IN_DICO=13 # all lines but " ZZZ"

# ---------------------------------------------------------------- author

echo "author"
for exe in dictionnary_build dictionnary_lookup grid_build grid_path solve score; do
    run "$exe" author
    if [ -n "$OUT" ]; then ok "$exe author: prints the author"; else bad "$exe author: prints the author" "empty stdout"; fi
    # the teacher: "author" is an error code, not used in normal play
    if [ "$RC" -ne 0 ]; then ok "$exe author: non-zero exit code ($RC)"; else bad "$exe author: non-zero exit code" "got 0"; fi
    expect_clean "$exe author"
done
run score author
printf '        (score author prints: %s)\n' "$OUT"
run score author OUI
if echo "$OUT" | grep -qi "auteur\|author"; then bad "author is only for a single 'author' argument" "score author OUI printed '$OUT'"; else ok "author is only for a single 'author' argument"; fi

# ---------------------------------------------------------------- score

echo "score"
run score OUI VIE
expect_out "score OUI VIE" "2"; expect_rc "score OUI VIE" 0; expect_clean "score OUI VIE"
run score DEUX MOTS
printf '        (score DEUX MOTS prints: %s, exit %s)\n' "$OUT" "$RC"
expect_rc "score DEUX MOTS" 0
run score
printf '        (score with no word prints: %s, exit %s)\n' "$OUT" "$RC"

# ---------------------------------------------------------------- dictionnary_build / lookup

echo "dictionnary_build"
run dictionnary_build "$INPUTS/dico.txt" "$WORK/dico.lex"
expect_silent "dictionnary_build"; expect_rc "dictionnary_build" 0; expect_clean "dictionnary_build"
run dictionnary_build "$INPUTS/dico_lf.txt" "$WORK/dico_lf.lex"
expect_rc "dictionnary_build (LF file)" 0

if cmp -s "$WORK/dico.lex" "$WORK/dico_lf.lex"; then ok "CRLF and LF dictionaries give the same .lex"; else bad "CRLF and LF dictionaries give the same .lex"; fi

# .lex header: 4 uint32 fields (header size, word count, cell count, cell size)
read -r H0 H1 H2 H3 < <(od -An -t u4 -N 16 "$WORK/dico.lex")
SIZE=$(wc -c <"$WORK/dico.lex" | tr -d ' ')
printf '        header: size=%s words=%s cells=%s cellsize=%s, file=%s bytes\n' "$H0" "$H1" "$H2" "$H3" "$SIZE"
[ "$H0" -ge 16 ] && ok ".lex header size is at least 4 fields" || bad ".lex header size is at least 4 fields" "$H0"
[ "$H1" = "$WORDS_IN_DICO" ] && ok ".lex header word count" || bad ".lex header word count" "expected $WORDS_IN_DICO, got $H1"
[ "$H3" -ge 12 ] && ok ".lex cell size is at least 3 fields of 4 bytes" || bad ".lex cell size is at least 3 fields" "$H3"
[ "$SIZE" = "$((H0 + H2 * H3))" ] && ok ".lex file size = header + cells * cell size" || bad ".lex file size = header + cells * cell size" "file $SIZE, computed $((H0 + H2 * H3))"

# an empty dictionary and a missing dictionary
: >"$INPUTS/empty.txt"
run dictionnary_build "$INPUTS/empty.txt" "$WORK/empty.lex"
printf '        (empty dictionary: exit %s)\n' "$RC"
run dictionnary_build "$INPUTS/does_not_exist.txt" "$WORK/x.lex"
expect_anomaly "dictionnary_build missing input"
[ -z "$ERR" ] && ok "dictionnary_build missing input: stderr empty" || printf '        (stderr: %s)\n' "$ERR"
run dictionnary_build "$INPUTS/dico.txt"
expect_anomaly "dictionnary_build missing parameter"
run dictionnary_build "$INPUTS/dico.txt" "$WORK/no_such_dir/x.lex"
expect_anomaly "dictionnary_build unwritable output"

echo "dictionnary_lookup"
lookup_case() { # WORD EXPECTED_RC
    run dictionnary_lookup "$WORK/dico.lex" "$1"
    expect_silent "lookup $1"
    expect_rc "lookup $1" "$2"
}
lookup_case BONJOUR 0
lookup_case BONJ 1
lookup_case BONJOURS 2
lookup_case XYZ 2
lookup_case AA 0 # a word that is also a prefix of AAS and AALENIENNE
lookup_case A 1
lookup_case AALENIENNE 0 # comment after the word
lookup_case AALENIENNE2 2
lookup_case ABACA 0 # "## comment"
lookup_case AAS 0 # weight after the word
lookup_case ZZZ 2 # line starting with a space is ignored
lookup_case QUE 0
lookup_case QU 1
lookup_case VIV 1
run dictionnary_lookup "$WORK/dico.lex" bonjour # the subject only has uppercase words, behaviour not specified
printf '        (lookup of a lowercase word: exit %s)\n' "$RC"
run dictionnary_lookup "$WORK/dico.lex" ""
printf '        (lookup of an empty word: exit %s)\n' "$RC"
expect_clean "lookup"
run dictionnary_lookup "$WORK/missing.lex" BONJOUR
expect_anomaly "lookup missing .lex"
run dictionnary_lookup "$WORK/dico.lex"
expect_anomaly "lookup missing word"
head -c 10 "$WORK/dico.lex" >"$WORK/truncated.lex"
run dictionnary_lookup "$WORK/truncated.lex" BONJOUR
expect_anomaly "lookup truncated .lex"
printf 'this is not a lex file at all, just text\n' >"$WORK/garbage.lex"
run dictionnary_lookup "$WORK/garbage.lex" BONJOUR
expect_anomaly "lookup garbage .lex"
# the same lookups on the .lex built from the LF file
run dictionnary_lookup "$WORK/dico_lf.lex" BONJ
expect_rc "lookup on the LF .lex" 1

# ---------------------------------------------------------------- grid_build

echo "grid_build"
run grid_build "$INPUTS/frequences.txt" 4 4
expect_rc "grid_build 4 4" 0; expect_clean "grid_build 4 4"
NLINES=$(printf '%s\n' "$OUT" | wc -l | tr -d ' ')
[ "$NLINES" = 1 ] && ok "grid_build: one line" || bad "grid_build: one line" "$NLINES lines"
NCELLS=$(printf '%s\n' "$OUT" | wc -w | tr -d ' ')
[ "$NCELLS" = 16 ] && ok "grid_build: 16 cells separated by spaces" || bad "grid_build: 16 cells" "$NCELLS cells: '$OUT'"
case "$OUT" in *"  "* | " "* | *" ") bad "grid_build: single spaces, no leading/trailing space" "'$OUT'" ;; *) ok "grid_build: single spaces, no leading/trailing space" ;; esac
ALLOWED=" A B C E G I J M O P QU R S T U V "
BADCELL=""
for c in $OUT; do case "$ALLOWED" in *" $c "*) ;; *) BADCELL="$BADCELL $c" ;; esac; done
[ -z "$BADCELL" ] && ok "grid_build: every cell comes from the frequency file (uppercase)" || bad "grid_build: cells outside the frequency file" "$BADCELL"
OUT1="$OUT"
run grid_build "$INPUTS/frequences.txt" 4 4
[ "$OUT" != "$OUT1" ] && ok "grid_build: two runs give two different grids" || bad "grid_build: two runs give two different grids" "'$OUT'"
run grid_build "$INPUTS/frequences.txt" 2 5
NCELLS=$(printf '%s\n' "$OUT" | wc -w | tr -d ' ')
[ "$NCELLS" = 10 ] && ok "grid_build 2 5: 10 cells" || bad "grid_build 2 5: 10 cells" "$NCELLS"
run grid_build "$INPUTS/only_qu.txt" 2 2
expect_out "grid_build with only QU" "QU QU QU QU"
run grid_build "$INPUTS/missing.txt" 4 4
expect_anomaly "grid_build missing frequency file"
run grid_build "$INPUTS/frequences.txt" 4
expect_anomaly "grid_build missing parameter"
run grid_build "$INPUTS/frequences.txt" a 4
expect_anomaly "grid_build non numeric size"
run grid_build "$INPUTS/frequences.txt" 0 4
expect_anomaly "grid_build zero rows"
printf 'A -3\n' >"$INPUTS/neg.txt"
run grid_build "$INPUTS/neg.txt" 2 2
expect_anomaly "grid_build negative frequency"

# ---------------------------------------------------------------- grid_path

echo "grid_path"
run grid_path OUI 4 4 $GRID
expect_out "grid_path OUI" "10 5 2"; expect_rc "grid_path OUI" 0; expect_clean "grid_path OUI"
if grep -q "$(printf '\r')" "$OUT_FILE"; then printf '        (note: stdout ends lines with CRLF, expected on Windows text mode, not on Linux)\n'; fi
run grid_path TOIT 4 4 $GRID
expect_silent "grid_path TOIT"; expect_rc "grid_path TOIT" 1
run grid_path QUE 4 4 $GRID
expect_out "grid_path QUE (QU cell is one cell)" "8 9"; expect_rc "grid_path QUE" 0
run grid_path VIVE 4 4 $GRID
expect_silent "grid_path VIVE (cell reuse)"; expect_rc "grid_path VIVE (cell reuse)" 1
run grid_path VIRE 4 4 $GRID
expect_out "grid_path VIRE" "6 2 3 7"
# non square grid: height then width.  A B C / D E F
run grid_path BED 2 3 A B C D E F
expect_out "grid_path BED on a 2x3 grid (rows then columns)" "1 4 3"; expect_rc "grid_path BED 2x3" 0
run grid_path ABF 2 3 A B C D E F
expect_out "grid_path ABF on a 2x3 grid" "0 1 5"; expect_rc "grid_path ABF 2x3" 0
run grid_path ABF 3 2 A B C D E F
expect_silent "grid_path ABF on a 3x2 grid (B and F are 2 rows apart)"; expect_rc "grid_path ABF on 3x2" 1
run grid_path BED 4 4 $GRID
expect_rc "grid_path absent word" 1
run grid_path OUI 4 4 G A I
expect_anomaly "grid_path too few cells"
run grid_path OUI 4
expect_anomaly "grid_path missing parameters"
run grid_path OUI x 4 $GRID
expect_anomaly "grid_path non numeric size"

# ---------------------------------------------------------------- solve

echo "solve"
run solve "$WORK/dico.lex" 3 4 4 $GRID
expect_rc "solve min 3" 0; expect_clean "solve min 3"
[ "$(printf '%s\n' "$OUT" | wc -l | tr -d ' ')" = 1 ] && ok "solve: one line" || bad "solve: one line" "'$OUT'"
EXPECTED="EVE OUI QUE VIE VIRE"
[ "$(sorted_words "$OUT")" = "$(sorted_words "$EXPECTED")" ] && ok "solve min 3: OUI VIE VIRE + QUE EVE, each word once" || bad "solve min 3 words" "expected [$EXPECTED], got [$OUT]"
case "$OUT" in *"  "* | " "* | *" ") bad "solve: words separated by single spaces" "'$OUT'" ;; *) ok "solve: words separated by single spaces" ;; esac
run solve "$WORK/dico.lex" 2 4 4 $GRID
[ "$(sorted_words "$OUT")" = "$(sorted_words "EVE OU OUI QUE VIE VIRE")" ] && ok "solve min 2 includes OU" || bad "solve min 2" "got [$OUT]"
run solve "$WORK/dico.lex" 4 4 4 $GRID
[ "$(sorted_words "$OUT")" = "$(sorted_words "VIRE")" ] && ok "solve min 4: only VIRE (QUE has 3 letters)" || bad "solve min 4" "got [$OUT]"
run solve "$WORK/dico.lex" 9 4 4 $GRID
expect_rc "solve min 9 (no word)" 0
printf '        (solve with no word prints: [%s], %s byte(s))\n' "$OUT" "$(wc -c <"$OUT_FILE" | tr -d ' ')"
run solve "$WORK/dico.lex" 3 2 3 A B C D E F
printf '        (solve on 2x3 with a dictionary without those words: [%s])\n' "$OUT"
cat >"$INPUTS/small.txt" <<'EOF'
BED
FED
ABE
CAB
EOF
run dictionnary_build "$INPUTS/small.txt" "$WORK/small.lex"
run solve "$WORK/small.lex" 3 2 3 A B C D E F
[ "$(sorted_words "$OUT")" = "$(sorted_words "ABE BED FED")" ] && ok "solve on a non square grid (CAB is not reachable)" || bad "solve on a non square grid" "got [$OUT]"
run solve "$WORK/missing.lex" 3 4 4 $GRID
expect_anomaly "solve missing .lex"
run solve "$WORK/dico.lex" 3 4 4
expect_anomaly "solve missing grid"
run solve "$WORK/dico.lex" x 4 4 $GRID
expect_anomaly "solve non numeric minimum"
run solve "$WORK/dico.lex" 3 4 4 G A I
expect_anomaly "solve too few cells"

# ---------------------------------------------------------------- a bigger dictionary

echo "bigger dictionary (performance)"
awk 'BEGIN {
    srand(7);
    letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    for (i = 0; i < 300000; i++) {
        n = 3 + int(rand() * 9); w = "";
        for (j = 0; j < n; j++) w = w substr(letters, 1 + int(rand() * 26), 1);
        print w;
    }
    print "OUI"; print "VIE"; print "VIRE";
}' >"$INPUTS/big.txt"
START=$(date +%s)
run dictionnary_build "$INPUTS/big.txt" "$WORK/big.lex"
expect_rc "build of 300000 words" 0
run dictionnary_lookup "$WORK/big.lex" VIRE
expect_rc "lookup in the big dictionary" 0
run solve "$WORK/big.lex" 3 4 4 $GRID
expect_rc "solve with the big dictionary" 0
MISSING=""
for w in OUI VIE VIRE; do case " $OUT " in *" $w "*) ;; *) MISSING="$MISSING $w" ;; esac; done
[ -z "$MISSING" ] && ok "solve with the big dictionary finds OUI VIE VIRE" || bad "solve with the big dictionary finds OUI VIE VIRE" "missing:$MISSING"
ELAPSED=$(($(date +%s) - START))
printf '        (build + lookup + solve took about %s s, .lex is %s bytes)\n' "$ELAPSED" "$(wc -c <"$WORK/big.lex" | tr -d ' ')"
[ "$ELAPSED" -le 20 ] && ok "big dictionary handled in 20 s or less" || bad "big dictionary handled in 20 s or less" "${ELAPSED}s"

echo
echo "passed: $PASS, failed: $FAIL"
[ "$FAIL" = 0 ]
