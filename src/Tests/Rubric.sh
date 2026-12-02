#!/bin/sh
set -eu

papertrail=$1
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"

expect() {
    if ! grep -Fq -- "$1" "$2"; then
        printf 'missing expected output: %s\n' "$1" >&2
        cat "$2" >&2
        exit 1
    fi
}

cat > demo.txt <<'SCRIPT'
check on
mkdir kitchen
cd kitchen
new menu.txt
open menu.txt
block maple
as alice add "Maple syrup"
as alice add "See [[extras.txt]]"
search maple
save
search map*
broken
new extras.txt
open extras.txt
backlinks
as bob add "Fresh fruit"
save
open menu.txt
as alice embed extras.txt
save
open extras.txt
as bob embed menu.txt
show
fork menu.txt weekend.txt
open weekend.txt
as bob edit 1 "Maple syrup and waffles"
save
open menu.txt
as alice edit 1 "Maple syrup and pancakes"
save
merge weekend.txt into menu.txt
wrong
take
show
rm extras.txt
broken
restore 1
show
check off
exit
SCRIPT
"$papertrail" demo.txt > demo.out
expect 'warning: line 1 contains blocked word "maple"' demo.out
expect 'no matches' demo.out
expect '1 match in 1 document (bloom: skipped for prefix queries)' demo.out
expect 'menu.txt -> extras.txt (link)' demo.out
expect 'error: embed rejected, it would create a cycle' demo.out
expect 'conflict on L1 (edit vs edit)' demo.out
expect 'choose keep, take or abort: take' demo.out
expect '1 applied, 0 skipped, 0 kept, 0 noted' demo.out
expect '1 [bob] Maple syrup and waffles' demo.out
expect '    [bob] Fresh fruit' demo.out
expect 'restored /kitchen/extras.txt' demo.out
expect 'invariants: all ok' demo.out
expect '0 live' demo.out

{
    printf '%s\n' 'new text.txt' 'open text.txt'
    printf 'as ada add "'
    i=0
    while [ "$i" -lt 200 ]; do
        printf 'é'
        i=$((i + 1))
    done
    printf '"\nas ada add "'
    i=0
    while [ "$i" -lt 201 ]; do
        printf 'é'
        i=$((i + 1))
    done
    printf '"\nprops text.txt\nexit\n'
} > utf8.txt
"$papertrail" utf8.txt > utf8.out
expect 'staged InsertLine(L1)' utf8.out
expect 'error: line text is longer than 200 characters' utf8.out
expect 'size: 401 bytes' utf8.out
expect '0 live' utf8.out

printf '%s\n' 'fuzz 42 1000' 'exit' > fuzz.txt
"$papertrail" fuzz.txt > fuzz.out
expect 'invariants: all ok (checked after 1000 commands)' fuzz.out
cp fuzz_42.txt original.txt
"$papertrail" fuzz.txt > fuzz-repeat.out
cmp original.txt fuzz_42.txt
"$papertrail" fuzz_42.txt > replay.out
if grep -Eq '^(error:|INVARIANT FAILED:|LEAK:)' replay.out; then
    grep -En '^(error:|INVARIANT FAILED:|LEAK:)' replay.out >&2
    exit 1
fi
expect '0 live' replay.out
printf '%s\n' 'rubric console tests passed'
