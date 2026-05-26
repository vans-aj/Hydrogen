#!/bin/bash
PASS=0; FAIL=0

run_test() {
    local desc="$1" code="$2" expected="$3"
    echo "$code" > _tmp.hy
    ./build/hydro _tmp.hy > /dev/null 2>&1
    ./out 2>/dev/null
    local got=$?
    if [ "$got" -eq "$expected" ]; then
        echo "  PASS [$desc] → $got"
        ((PASS++))
    else
        echo "  FAIL [$desc] → got $got, expected $expected"
        ((FAIL++))
    fi
}

echo "── Arithmetic ────────────────────────────────"
run_test "addition"          "exit(10 + 5);"         15
run_test "subtraction"       "exit(20 - 8);"         12
run_test "multiplication"    "exit(6 * 7);"           42
run_test "division"          "exit(20 / 4);"           5
run_test "precedence *>"     "exit(2 + 3 * 4);"       14
run_test "parens override"   "exit((2 + 3) * 4);"     20
run_test "nested parens"     "exit((2 + (3 * 4)) - 1);" 13
run_test "chained ops"       "exit(100 - 10 - 5);"    85

echo "── Variables ─────────────────────────────────"
run_test "single var"        "let x = 42; exit(x);"          42
run_test "two vars add"      "let a=15; let b=10; exit(a+b);" 25
run_test "var in expr"       "let x=7; exit(x * x);"         49
run_test "var reassign expr" "let a=3; let b=a+2; exit(b);"   5

echo "── Comparisons ───────────────────────────────"
run_test "eq true"    "exit(5 == 5);"   1
run_test "eq false"   "exit(5 == 6);"   0
run_test "neq true"   "exit(4 != 5);"   1
run_test "neq false"  "exit(5 != 5);"   0
run_test "lt true"    "exit(3 < 5);"    1
run_test "lt false"   "exit(5 < 3);"    0
run_test "gt true"    "exit(7 > 2);"    1
run_test "gt false"   "exit(2 > 7);"    0
run_test "lte eq"     "exit(5 <= 5);"   1
run_test "lte less"   "exit(4 <= 5);"   1
run_test "lte false"  "exit(6 <= 5);"   0
run_test "gte eq"     "exit(5 >= 5);"   1
run_test "gte greater" "exit(6 >= 5);"  1
run_test "gte false"  "exit(4 >= 5);"   0

echo "── If / Else ─────────────────────────────────"
run_test "if true branch"  "if (1) { exit(10); } else { exit(20); }" 10
run_test "if false branch" "if (0) { exit(10); } else { exit(20); }" 20
run_test "if no else true" "if (1) { exit(5); } exit(9);"             5
run_test "if no else fall" "if (0) { exit(5); } exit(9);"             9
run_test "nested if"       "let x=3; if(x>2){ if(x<5){ exit(1); } } exit(0);"  1

echo "── Scoping ───────────────────────────────────"
run_test "scope local gone" "let x=1; { let y=2; } exit(x);"                  1
run_test "outer in scope"   "let x=10; { let y=5; exit(x+y); }"               15
run_test "scope arithmetic" "let a=4; let b=3; { let c=a-b; exit(c); }"        1

echo "── Complex programs ──────────────────────────"
run_test "abs-like"  "let a=3; let b=10; if(a>b){ exit(a-b); } else { exit(b-a); }" 7
run_test "clamp"     "let v=15; let lo=0; let hi=10; if(v>hi){ exit(hi); } exit(v);" 10

echo ""
echo "Results: $PASS passed, $FAIL failed"
[ $FAIL -eq 0 ] && exit 0 || exit 1
