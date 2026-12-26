#!/bin/sh
# docs.sh: the PDF manual -> build/docs/EPBASH_kezikonyv.pdf
#   from docs/kezikonyv.md, the list of changes in README.md, docs/kezikonyv.css, kepek/ and the pages of man/ (tools/mkdoc.py)
# Needs Python 3, Chrome or Chromium (BROWSER=... to choose) and the DejaVu fonts;
# pdftotext (poppler) only for the page numbers in the contents, without it the links are still there.
set -e
cd "$(dirname "$0")"
B=${BROWSER:-}
if [ -z "$B" ]; then
  for c in google-chrome google-chrome-stable chromium chromium-browser; do
    if command -v $c >/dev/null 2>&1; then B=$c; break; fi
  done
fi
[ -n "$B" ] || { echo "docs.sh: no Chrome/Chromium found (set BROWSER=...)"; exit 1; }
O=build/docs; mkdir -p $O
pdf() {
  python3 tools/mkdoc.py $O/kezikonyv.html "$@"
  "$B" --headless --no-sandbox --disable-gpu --no-pdf-header-footer --generate-pdf-document-outline \
       --print-to-pdf="$O/EPBASH_kezikonyv.pdf" "file://$PWD/$O/kezikonyv.html" 2>/dev/null
}
rm -f $O/EPBASH_kezikonyv.pdf
pdf
if command -v pdftotext >/dev/null 2>&1; then
  pdftotext $O/EPBASH_kezikonyv.pdf $O/pages.txt
  pdf $O/pages.txt
fi
[ -s $O/EPBASH_kezikonyv.pdf ] || { echo "docs.sh: Chrome did not make the PDF"; exit 1; }
python3 tools/pdflinks.py $O/EPBASH_kezikonyv.pdf
echo "== $O/EPBASH_kezikonyv.pdf"
