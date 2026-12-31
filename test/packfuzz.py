"""packfuzz.py SEED N: random scripts with many small and big variables, arrays, functions and subshells for epdiff.py (the shell moves its variables on the heap while a script runs)"""
import random, sys
r = random.Random(int(sys.argv[1])); out = []
for _ in range(int(sys.argv[2])):
    L = ['f(){ local v2=$1$1 z=9; %s; v4=$v2; echo ${#v2} ${v2:0:9}; }' % r.choice(['echo in', 'v5=${v5}ab', 'v6=(1 2 "$1")'])]; n = 0
    def big(): return '$(seq %d)' % r.randint(1, 230)
    for k in range(r.randint(14, 30)):
        v = 'v%d' % r.randint(1, 9); w = 'v%d' % r.randint(1, 9); c = r.randint(0, 13)
        L.append([lambda: '%s=%s' % (v, big()), lambda: 'unset %s' % v, lambda: '%s=${%s:0:%d}' % (v, w, r.randint(0, 900)),
                  lambda: 'unset %s; %s=(a "b c" %d)' % (v, v, r.randint(0, 99)), lambda: '%s[%d]=x%d' % (v, r.randint(0, 5), k), lambda: 'f %d' % r.randint(1, 9999),
                  lambda: '(%s=sub; echo ${#%s} ${%s:0:20})' % (v, v, v), lambda: 'echo "$%s" | tail -1' % v, lambda: 'for i in 1 2 3; do n%d=$i$i; done' % r.randint(1, 20),
                  lambda: 'echo ${%s#$(echo 1)} | cut -c1-30' % v, lambda: 'case ${#%s} in ?|??) echo short;; *) echo long;; esac' % v, lambda: 'echo ${#%s[@]} ${!%s[@]}' % (v, v),
                  lambda: 'g%d(){ echo g%d $1; }; g%d $n1' % (k % 4, k, k % 4), lambda: 'printf "%%s\\n" "$%s" | wc -c; %s=' % (v, v)][c]())
    L.append('for i in 1 2 3 4 5 6 7 8 9; do eval "echo \\${#v$i} \\"\\$v$i\\" | tail -1 | cut -c1-60"; done')
    s = ''
    for x in L: s += x + (r.choice(['\n', '; ', '; ', '; ']))
    out.append(s.rstrip('; \n'))
print('\n###\n'.join(out))
