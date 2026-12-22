# text tools in a pipe: totals by town
while read what n town; do
  eval "t_$town=\$(( \${t_$town:-0} + n ))"
done < sales.txt
for v in ${!t_*}; do echo "${v#t_} ${!v}"; done | sort -k2 -rn
echo "---"; grep -c plum sales.txt; cut -d' ' -f1 sales.txt | sort | uniq -c | sort -rn
