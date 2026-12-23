#!/bin/bash
# Get the newest version from GitHub. Goes back to the old one if it will not start.
main() {
  cd "$(dirname "$0")" || return 1
  if [ -s "$HOME/barcodequest.log" ]; then
    echo "Last run said:"; grep -v "^pygame\|^Hello" "$HOME/barcodequest.log" | tail -6; echo
  fi
  local old new
  old=$(git rev-parse HEAD) || return 1
  echo "Checking GitHub..."
  if ! git pull -q --ff-only; then
    echo "UPDATE FAILED. Check Wi-Fi. Your current version still works."; return 1
  fi
  new=$(git rev-parse HEAD)
  if [ "$old" = "$new" ]; then echo "Already up to date."
  else git log --format='- %s' "$old..$new" | head -8; fi
  echo "Building and testing..."
  if /usr/bin/python3 game.py --test >/tmp/bq-test.log 2>&1; then
    echo "READY: $(git log -1 --format='%h %s')"
  else
    tail -6 /tmp/bq-test.log
    if [ "$old" != "$new" ]; then git reset -q --keep "$old" && echo "New version is broken. Went back to the old one."; fi
    return 1
  fi
}
main "$@"; result=$?
if [ -t 0 ]; then read -rp "Press Enter to close. "; fi
exit $result
