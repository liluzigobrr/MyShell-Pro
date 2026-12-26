#!/bin/bash
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
printf 'pwd\n' | ./myshell > /tmp/myshell-test.out
grep -q "$ROOT" /tmp/myshell-test.out
printf 'echo hello\nexit\n' | ./myshell > /tmp/myshell-test.out
grep -q "hello" /tmp/myshell-test.out
printf 'echo pipeline | tr a-z A-Z\nexit\n' | ./myshell > /tmp/myshell-test.out
grep -q "PIPELINE" /tmp/myshell-test.out
printf 'echo redirected > /tmp/myshell-redir.txt\nexit\n' | ./myshell >/dev/null
grep -q "redirected" /tmp/myshell-redir.txt
echo "All basic tests passed."
