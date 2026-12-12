#!/usr/bin/env bash
# The uploaded source lacks .git and its submodules. If this is a real git checkout use
# the normal path; otherwise clone each .gitmodules entry at its default-branch HEAD.
# WARNING: the fallback is NOT reproducible (no pinned commits). Prefer pushing a real
# upstream clone with `git clone --recurse-submodules` to GitHub.
set -euo pipefail
cd "$(dirname "$0")/../.."
if [ -d .git ] && git submodule status >/dev/null 2>&1; then
	git submodule update --init --recursive --depth 1
	exit 0
fi
git config -f .gitmodules --get-regexp '\.path$' | while read -r key path; do
	name=${key%.path}
	url=$(git config -f .gitmodules --get "$name.url")
	if [ -z "$(ls -A "$path" 2>/dev/null)" ]; then
		echo "cloning $url -> $path"
		rm -rf "$path"
		git clone --depth 1 --recurse-submodules "$url" "$path"
	fi
done
