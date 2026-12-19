#!/usr/bin/env bash
# SHA-256 checksums + release manifest (white paper 11.8, 14.3).
set -euo pipefail
OUT="${1:?output dir}"
cd "$OUT"
shopt -s nullglob
files=( *.deb *.AppImage *.msi *.exe )
sha256sum "${files[@]}" > SHA256SUMS
{
  echo "{"
  echo "  \"name\": \"Virtual ATEM Studio\","
  echo "  \"version\": \"${VAS_VERSION:-1.1.0}\","
  echo "  \"date\": \"$(date -u +%Y-%m-%dT%H:%M:%SZ)\","
  echo "  \"commit\": \"$(git -C "$(dirname "$0")/.." rev-parse --short HEAD 2>/dev/null || echo unknown)\","
  echo "  \"artifacts\": ["
  n=${#files[@]}; i=0
  for f in "${files[@]}"; do
    i=$((i+1)); sep=$([[ $i -lt $n ]] && echo "," || echo "")
    echo "    {\"file\": \"$f\", \"bytes\": $(stat -c %s "$f"), \"sha256\": \"$(sha256sum "$f" | cut -d' ' -f1)\"}$sep"
  done
  echo "  ]"
  echo "}"
} > release-manifest.json
cat SHA256SUMS
