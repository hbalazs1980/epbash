# a menu (select) with awk, an associative array and a trap
trap 'echo Bye!' EXIT
PS3="Your choice? "
cd /demo
select what in "all lines" "total by item (awk)" "lines by town (array)" quit; do
  case $REPLY in
    1) cat sales.txt;;
    2) awk '{s[$1]+=$2; t+=$2} END{for(i in s) printf "%-8s%4d  %4.1f %%\n", i, s[i], 100*s[i]/t}' sales.txt;;
    3) declare -A c=(); while read a n town; do ((c[$town]++)); done < sales.txt
       for k in "${!c[@]}"; do echo "$k: ${c[$k]}"; done;;
    4) break;;
    *) echo "There is no $REPLY";;
  esac
done
