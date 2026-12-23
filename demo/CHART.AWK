# bar chart of the totals:  awk -f chart.awk sales.txt
function bar(n,   s) { while (n-- > 0) s = s "*"; return s }
{ total[$1] += $2; all += $2 }
END {
  for (k in total) printf "%-8s%4d %5.1f%% %s\n", k, total[k], 100 * total[k] / all, bar(total[k])
  print "together", all
}
