#!/bin/bash
# Get the newest version from GitHub. Goes back to the old one if it will not start.
main() {
  date
  cd "$(dirname "$0")" || return 1
  if [ -s "$HOME/barcodequest.log" ]; then
    echo "Last run said:"; grep -v "^pygame\|^Hello" "$HOME/barcodequest.log" | tail -6; echo
  fi
  local old new
  exec 9<core.cpp || return 1
  if ! flock -n -s 9; then
    echo "A build is already running."; return 1
  fi
  flock -u 9
  exec 8>"$HOME/.barcodequest-update.lock" || return 1
  flock -n 8 || { echo "An update is already running."; return 1; }
  export GIT_TERMINAL_PROMPT=0
  export OPENBLAS_NUM_THREADS=1
  old=$(git rev-parse HEAD) || return 1
  echo "Downloading from GitHub..."
  # Keep pack processing small and abort stalled HTTP transfers.
  # Git only integrates a successfully fetched fast-forward.

  if ! git -c pack.threads=1 -c core.deltaBaseCacheLimit=8m -c core.packedGitWindowSize=4m \
      -c core.packedGitLimit=16m -c gc.auto=0 -c http.maxRequests=1 \
      -c http.lowSpeedLimit=256 -c http.lowSpeedTime=45 pull --progress --no-tags --ff-only; then
    echo "Download or checkout failed. See ~/bq-update.log."; return 1
  fi
  new=$(git rev-parse HEAD)
  if [ "$old" = "$new" ]; then echo "Already up to date."
  else git log --format='- %s' "$old..$new" | head -8; fi
  echo "Building and testing..."
  if /usr/bin/python3 -u game.py --test; then
    echo "READY: $(git log -1 --format='%h %s')"
  else
    echo "Build or test failed. See ~/bq-update.log."
    if [ "$old" != "$new" ]; then git reset -q --keep "$old" && echo "New version is broken. Went back to the old one."; fi
    return 1
  fi
}
umask 077
main "$@" 2>&1 | tee -a "$HOME/bq-update.log"
result=${PIPESTATUS[0]}
if [ -t 0 ]; then read -rp "Press Enter to close. "; fi
exit $result
