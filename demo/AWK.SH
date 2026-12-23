# what awk can do: run it with   demo/awk.sh
cd /demo
next() { read -r -p "--- ENTER: next ---" x; echo; }

echo "1. Columns: item and town of every sale over 10"
awk '$2 > 10 {print $1 " -> " $3}' sales.txt
next

echo "2. Totals in an array, with a bar chart"
awk -f chart.awk sales.txt
next

echo "3. Average and the biggest sale of every town"
awk '{ sum[$3] += $2; n[$3]++; if ($2 > max[$3]) { max[$3] = $2; what[$3] = $1 } }
END { for (t in sum) printf "%-10s average %6.2f   biggest: %s (%d)\n", t, sum[t]/n[t], what[t], max[t] }' sales.txt
next

echo "4. The most frequent words of the demo scripts"
cat *.sh | awk '{ $0 = tolower($0); gsub(/[^a-z]+/, " "); for (i = 1; i <= NF; i++) if (length($i) > 3) w[$i]++ }
END { for (k in w) if (w[k] > 2) print w[k], k }' | sort -rn | head -n 6
next

echo "5. It can calculate too: loan of 1000, 12 months, 1.5 % a month"
awk 'BEGIN { d = 1000; r = 0.015; p = d * r / (1 - (1 + r) ^ -12)
  printf "pay %.2f a month\n", p
  for (m = 1; m <= 12; m++) { i = d * r; d -= p - i; if (m % 3 == 0) printf "month %2d: %7.2f left\n", m, d < 0 ? 0 : d } }'
