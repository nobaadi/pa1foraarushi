#!/usr/bin/env bash
# tests/integration/test_system_programs_new.sh
#
# Verifies the three student-written system programs: cat, wc, grep.

set -euo pipefail

# cat should print the contents of a file
OUTPUT=$(printf "cat files/file1.txt\nexit\n" | timeout 5s ./cseshell)
if ! echo "$OUTPUT" | grep -F "Hello" > /dev/null; then
  echo "FAIL: cat did not print file contents"
  echo "----- shell output -----"
  echo "$OUTPUT"
  echo "------------------------"
  exit 1
fi

# wc should print line/word/char counts
OUTPUT=$(printf "wc files/file1.txt\nexit\n" | timeout 5s ./cseshell)
if ! echo "$OUTPUT" | grep -F "file1.txt" > /dev/null; then
  echo "FAIL: wc did not output filename"
  echo "----- shell output -----"
  echo "$OUTPUT"
  echo "------------------------"
  exit 1
fi

# grep should find matching lines
OUTPUT=$(printf "grep Lorem files/lorem_ipsum.txt\nexit\n" | timeout 5s ./cseshell)
if ! echo "$OUTPUT" | grep -F "Lorem" > /dev/null; then
  echo "FAIL: grep did not find 'Lorem' in lorem_ipsum.txt"
  echo "----- shell output -----"
  echo "$OUTPUT"
  echo "------------------------"
  exit 1
fi

echo "PASS: cat, wc, and grep work through the shell"
