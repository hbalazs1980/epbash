# the first script: variables, a function, loops
greet() { local who=${1:-world}; echo "Hello, $who!"; }
greet
greet Enterprise
for i in {1..5}; do printf '%d squared is %3d\n' $i $((i*i)); done
