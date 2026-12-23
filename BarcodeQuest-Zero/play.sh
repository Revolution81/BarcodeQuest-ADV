#!/bin/bash
# The home screen hides error messages, so keep the last run's output in a file.
cd "$(dirname "$0")" || exit 1
if [ -t 1 ]; then exec /usr/bin/python3 game.py "$@"; fi
exec /usr/bin/python3 -u game.py "$@" >"$HOME/barcodequest.log" 2>&1
