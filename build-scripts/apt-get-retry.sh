#!/bin/bash

# Runs apt-get, retrying on transient repository failures: a package with an
# unexpected size, a temporary 404, or a mirrored index not yet updated.
# Between attempts the package lists are refreshed and the process pauses.

# $@ - apt-get arguments, e.g. install -y cmake

set -e

N_ATTEMPTS=3
PAUSE_SECONDS=30

if [ "$(id -u)" = "0" ] || ! command -v sudo >/dev/null 2>&1; then
	SUDO=
else
	SUDO=sudo
fi

attemptN=1
while true; do
	if $SUDO env DEBIAN_FRONTEND=noninteractive \
		apt-get -o Acquire::Retries=5 "$@"; then
		break
	elif [ "$attemptN" -ge "$N_ATTEMPTS" ]; then
		echo >&2 "apt-get $* failed after $N_ATTEMPTS attempts"
		exit 1
	else
		echo >&2 "apt-get $* failed (attempt $attemptN of $N_ATTEMPTS), retrying"
		$SUDO apt-get -o Acquire::Retries=5 update || true
		sleep "$PAUSE_SECONDS"
		attemptN=$((attemptN + 1))
	fi
done
