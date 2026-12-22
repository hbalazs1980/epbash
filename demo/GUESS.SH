# guess the number
n=$((RANDOM % 100 + 1)); tries=0
echo "I thought of a number between 1 and 100."
while true; do
  read -p "Your guess: " g || break
  [[ $g =~ ^[0-9]+$ ]] || { echo "A number, please."; continue; }
  ((tries++))
  if ((g < n)); then echo "Bigger!"
  elif ((g > n)); then echo "Smaller!"
  else echo "Yes! You needed $tries guesses."; break; fi
done
