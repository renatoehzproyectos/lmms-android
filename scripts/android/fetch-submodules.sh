#!/usr/bin/env bash
# Ensure every .gitmodules entry has real content on disk.
# Prefer git submodule update; if gitlinks are broken (zip import),
# fall back to shallow clones of each URL.
set -euo pipefail
cd "$(dirname "$0")/../.."

CRUMBS='CMakeLists.txt|Makefile|Makefile.in|Makefile.am|configure.ac|configure.py|autogen.sh|.gitignore|LICENSE|Home.md|license.txt|README.md|README'

has_crumb() {
	local path="$1"
	local f
	for f in CMakeLists.txt Makefile Makefile.in Makefile.am configure.ac configure.py autogen.sh .gitignore LICENSE Home.md license.txt README.md README; do
		if [ -f "$path/$f" ]; then
			return 0
		fi
	done
	return 1
}

# Best-effort submodule update when git knows about them
if [ -d .git ]; then
	git submodule update --init --recursive --depth 1 || true
fi

# Force-clone any path that still has no recognizable content
git config -f .gitmodules --get-regexp '\.path$' | while read -r key path; do
	name=${key%.path}
	url=$(git config -f .gitmodules --get "$name.url" || true)
	branch=$(git config -f .gitmodules --get "$name.branch" || true)
	if [ -z "$url" ]; then
		continue
	fi
	if has_crumb "$path"; then
		echo "ok: $path"
		continue
	fi
	echo "cloning $url -> $path"
	rm -rf "$path"
	mkdir -p "$(dirname "$path")"
	if [ -n "$branch" ]; then
		git clone --depth 1 --recurse-submodules -b "$branch" "$url" "$path"
	else
		git clone --depth 1 --recurse-submodules "$url" "$path"
	fi
done
