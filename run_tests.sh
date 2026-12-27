#!/bin/bash
cd "$(dirname "$0")"
pass=0; fail=0
check() {   # test name, expected text, what it proves
    out=$(systemd-run --user --scope -q ./build/safezone ./build/$1 2>&1)
    if grep -q "$2" <<< "$out"; then r=PASS; ((pass++)); else r=FAIL; ((fail++)); fi
    printf '%-4s  %-14s %s\n' "$r" "$1" "$3"
}
echo "SafeZone test report"
check write_test   "Write blocked"           "Filesystem is read-only"
check syscall_test "unshare blocked"         "Dangerous system call blocked"
check network_test "Network is unreachable"  "No network access"
check hide_test    "Home folders HIDDEN"     "Personal files hidden"
check memory_test  "Blocked: memory limit"   "Memory limit enforced"
check pid_test     "Blocked: process limit"  "Process limit enforced"
check cpu_test     "Verdict: Completed"      "Normal program completes"
check timeout_test "Blocked: time limit"     "Time limit enforced"
echo "Passed: $pass   Failed: $fail"
