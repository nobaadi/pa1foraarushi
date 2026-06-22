#!/usr/bin/env bash
# tests/integration/test_rc_file.sh
#
# Verifies that the shell reads .cseshellrc on startup and applies PATH=

set -euo pipefail

OUTPUT=$(printf "env\nexit\n" | timeout 3s ./cseshell)

if ! echo "$OUTPUT" | grep -F "PATH=" > /dev/null; then
  echo "FAIL: PATH not set after loading .cseshellrc"
  echo "----- shell output -----"
  echo "$OUTPUT"
  echo "------------------------"
  exit 1
fi

echo "PASS: .cseshellrc loaded and PATH was set"
