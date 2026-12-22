# copies the changed .txt and .sh files into the directory bak
[ -d bak ] || mkdir bak
for f in *.txt *.sh; do
  [ -f "$f" ] || continue
  if ! cmp "$f" "bak/$f" >/dev/null 2>&1; then cp "$f" bak && echo "saved: $f"; fi
done
