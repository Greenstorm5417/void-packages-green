#!/usr/bin/env bash
# Pin a package to a commit: ./update.sh <package> [commit]
set -euo pipefail
cd "$(dirname "$0")"
pkg=${1:?usage: update.sh <package> [commit]}
t=srcpkgs/$pkg/template
[[ -f $t ]] || { echo "no such package: $pkg" >&2; exit 1; }
home=$(sed -n 's/^homepage="\(.*\)"/\1/p' "$t")
old=$(sed -n 's/^_commit=//p' "$t")
new=${2:-$(git ls-remote "$home" HEAD | cut -f1)}
[[ $new =~ ^[0-9a-f]{40}$ ]] || { echo "need a full 40-character commit" >&2; exit 1; }
[[ $new != "$old" ]] || { echo "$pkg is already at $new"; exit 0; }
tmp=$(mktemp); trap 'rm -f "$tmp"' EXIT
curl -fsSL "$home/archive/$new.tar.gz" -o "$tmp"
sum=$(sha256sum "$tmp" | cut -d' ' -f1)
rev=$(sed -n 's/^revision=//p' "$t")
sed -i -e "s/^_commit=.*/_commit=$new/" -e "s/^checksum=.*/checksum=$sum/" \
  -e "s/^revision=.*/revision=$((rev + 1))/" "$t"
git --no-pager diff -- "$t"
echo "Review upstream: $home/compare/$old...$new"
