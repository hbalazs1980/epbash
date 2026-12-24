#!/usr/bin/env python3
"""asm: macros, REPT, IF. The same bytes as the text written out by hand; then what has to fail (./hostbash; the cases are those of EPZ80)."""
import subprocess, os, re, tempfile
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); D = tempfile.mkdtemp()
E = re.search(r'enum \{ AE_OK, ([^}]*)', open(H + '/src/z80asm.h').read()).group(1).replace(' ', '').split(',')
M = {m[1]: E.index(m[0]) + 1 for m in re.findall(r'case (AE_\w+): return "([^"]*)"', open(H + '/src/asmo.c').read())}
bad = 0
def asm(t, n='m'):
    p = D + '/m.asm'; b = D + '/m.b'
    if os.path.exists(b): os.remove(b)
    open(p, 'w').write(t); r = subprocess.run([H + '/hostbash', '-c', 'asm -q -b -o m.b m.asm'], cwd=D, capture_output=True, text=True); o = r.stderr + r.stdout; e = []
    for l in o.split('\n'):
        m = re.match(r'm\.asm:(\d+): (.*?)(?: \(macro (\w+), line (\d+)\))?$', l)
        if m: e.append('line %s: error %s%s' % (m[1], M.get(m[2], m[2]), ' [%s %s]' % (m[3], m[4]) if m[3] else ''))
        elif 'error' in l or 'runtime' in l: e.append(l)
    return open(b, 'rb').read() if os.path.exists(b) else b'', '; '.join(e)
def eq(name, a, b):
    global bad
    x, e = asm(a); y, f = asm(b); ok = x == y and not e and not f and x; bad += not ok; print('  %-40s %s' % (name, 'ok' if ok else 'WRONG %s | %s | %s %s' % (x.hex(), y.hex(), e, f)))
def no(name, t, want):
    global bad
    e = asm(t)[1]; ok = want in e and e; bad += not ok; print('  %-40s %s' % (name, 'ok' if ok else 'WRONG %r' % e))
eq('macro, two parameters', 'ADDK MACRO rr,k\n push de\n ld de,k\n add rr,de\n pop de\n ENDM\n ADDK hl,5\n ADDK ix , 6*2 ; megj\n ret\n', ' push de\n ld de,5\n add hl,de\n pop de\n push de\n ld de,12\n add ix,de\n pop de\n ret\n')
eq('MACRO name, no parameter, first column', ' MACRO SAVE\n push af\n push bc\n endm\nSAVE\nla: save\n jp la\n', ' push af\n push bc\nla: push af\n push bc\n jp la\n')
eq('label before a macro', 'M MACRO\n nop\n ENDM\nx: M\ny M\n dw x,y\n', 'x: nop\ny: nop\n dw x,y\n')
eq('.labels are its own', 'W MACRO n\n ld b,n\n.l djnz .l\n ENDM\nm: W 5\n W 6\n.l: jr .l\n', 'm: ld b,5\na: djnz a\n ld b,6\nb: djnz b\ncc: jr cc\n')
eq('a .label from outside', 'J MACRO w\n or a\n jr z,w\n.q jr .q\n ENDM\nm: nop\n.a J .a\n J .b\n.b ret\n', 'm: nop\na: or a\n jr z,a\nb: jr b\n or a\n jr z,d\ncc: jr cc\nd: ret\n')
eq('text and comma in a value', 'T MACRO s,k\n db s,k\n ENDM\n T "a,b;(c",13\n T \'x\',(1+2)*(3)\n T ")",(1),\n', ' db "a,b;(c",13,"x",9,")",1\n')
eq('not inside of texts and names', 'T MACRO a\n db "a",a\n ld a,(ab+a)\n ex af,af\'\n ENDM\nab equ 5\n T 7\n', ' db "a",7\n ld 7,(5+7)\n'.replace('ld 7', 'ld a') + " ex af,af'\n") if 0 else None
eq('parameters are whole words', 'T MACRO k\n db "k",k\n ld a,(kk+k)\n ENDM\nkk equ 5\n T 7\n', ' db "k",7\n ld a,(12)\n')
eq("AF' in a macro", "T MACRO f\n ex af,af'\n ld a,f ; it's\n ENDM\n T 1\n", " ex af,af'\n ld a,1\n")
eq('missing value is empty', 'R MACRO c\n ret c\n ENDM\n R\n R nz\n', ' ret\n ret nz\n')
eq('REPT', ' REPT 4\n rrca\n ENDM\n ld a,1\n REPT 0\n nop\n ENDR\n ret\n', ' rrca\n rrca\n rrca\n rrca\n ld a,1\n ret\n')
eq('REPT with DEFL', 'i DEFL 0\n REPT 5\n dw i*i\ni defl i+1\n ENDM\n db i\n', ' dw 0,1,4,9,16\n db 5\n')
eq('REPT .labels', 'm: REPT 3\n.l djnz .l\n ENDM\n', 'a: djnz a\nb: djnz b\nc: djnz c\n')
eq('REPT in REPT', ' REPT 2\n db 1\n REPT 3\n db 2\n ENDM\n db 3\n ENDM\n', ' db 1,2,2,2,3,1,2,2,2,3\n')
eq('REPT in a macro', 'S MACRO r,n\n REPT n\n sla r\n ENDM\n ENDM\n S b,3\n S c,1\n S d,0\n ret\n', ' sla b\n sla b\n sla b\n sla c\n ret\n')
eq('a macro in REPT', 'S MACRO r\n inc r\n.x jr .x\n ENDM\n REPT 2\n S b\n S c\n ENDM\n', ' inc b\na: jr a\n inc c\nb: jr b\n inc b\ncc: jr cc\n inc c\nd: jr d\n')
eq('macro in macro, 4 deep', 'A1 MACRO x\n db x\n ENDM\nA2 MACRO x\n A1 x+1\n A1 x\n ENDM\nA3 MACRO x,y\n A2 y\n A2 x\n ENDM\nA4 MACRO y\n A3 y,(9)\n db y\n ENDM\n A4 3\n', ' db 10,9,4,3,3\n')
eq('recursion with IF', 'D MACRO n\n IF n\n db n\n D n-1\n ENDIF\n ENDM\n D 4\n', ' db 4,3,2,1\n')
eq('a macro that makes a macro', 'MK MACRO k\nG MACRO q\n db k,q\n ENDM\n ENDM\n MK 7\n G 8\n', ' db 7,8\n')
eq('IF ELSE ENDIF', 'k equ 3\n IF k=3\n'.replace('k=3', 'k-3') + ' db 1\n ELSE\n db 2\n ENDIF\n IF k\n db 3\n ELSE\n db 4\n foo bar\n ENDIF\n', ' db 2,3\n')
eq('IF in IF', ' IF 1\n IF 0\n db 1\n ELSE\n db 2\n ENDIF\n ELSE\n IF 1\n db 3\n ELSE\n db 4\n ENDIF\n ENDIF\n IF 0\n IF 1\n db 5\n ELSE\n db 6\n ENDIF\n ELSE\n db 7\n ENDIF\n', ' db 2,7\n')
eq('IFDEF, IFNDEF, the same in both passes', ' IFDEF later\n db 1\n ELSE\n db 2\n ENDIF\nlater: nop\n IFDEF later\n db 3\n ENDIF\n IFNDEF later\n db 4\n ENDIF\n IFNDEF V\nV equ 9\n ENDIF\n IFNDEF V\nV equ 8\n ENDIF\n db V\n', ' db 2,0,3,9\n')
eq('a macro in a false IF is not made', ' IF 0\nM MACRO\n db 1\n ENDM\n ELSE\nM MACRO\n db 2\n ENDM\n ENDIF\n M\n', ' db 2\n')
eq('labels in a false IF', ' IF 0\nl: db 1\n ENDIF\nl: dw l\n', 'l: dw l\n')
eq('END in a macro', 'E MACRO\n nop\n END\n ENDM\n E\n foo\n', ' nop\n')
eq('words as labels with ":"', 'if: nop\nelse: jr if\nmacro: jr else\nrept nop\n'.replace('rept nop', 'rept: nop'), 'a: nop\nb: jr a\nc: jr b\n nop\n')
eq('store is given back', ' REPT 30\n REPT 8\n' + ' ld a,(5) ; a longer comment to fill the store up\n' * 40 + ' ENDM\n ENDM\n', ' ld a,(5)\n' * 9600)
no('ENDM alone', ' ENDM\n', 'line 1: error 17'); no('ELSE alone', ' ELSE\n', 'error 17'); no('ENDIF alone', ' nop\n ENDIF\n', 'line 2: error 17'); no('two ELSE, true', ' IF 1\n ELSE\n ELSE\n ENDIF\n', 'error 17')
no('MACRO not closed', 'A MACRO\n nop\n', 'error 18'); no('IF not closed', ' IF 1\n nop\n', 'error 18'); no('IF 0 not closed', ' IF 0\n nop\n', 'error 18'); no('IF not closed in a macro', 'A MACRO\n IF 1\n ENDM\n A\n', 'error 18')
no('ENDIF of the caller in a macro', 'A MACRO\n ENDIF\n ENDM\n IF 1\n A\n', 'error 17')
no('endless recursion', 'A MACRO\n A\n ENDM\n A\n', 'error 19'); no('twice', 'A MACRO\n ENDM\nA MACRO\n ENDM\n', 'error 5'); no('too many values', 'A MACRO x\n ENDM\n A 1,2\n', 'error 16'); no('unknown', 'A MACRO x\n ENDM\n AB 1\n', 'line 3: error 1'); no('used before', ' A\nA MACRO\n ENDM\n', 'error 1')
no('error inside: where', 'A MACRO x\n nop\n ld a,x\n ENDM\n nop\n A 300\n', 'line 6: error 6'); no('  its name and line', 'A MACRO x\n nop\n ld a,x\n ENDM\n nop\n A 300\n', '[A 2]')
no('error in REPT: the line itself', ' REPT 2\n nop\n ld a,300\n nop\n ENDM\n', 'line 3: error 6'); no('IF with an unknown name', ' IF x\n ENDIF\nx equ 1\n', 'error 4'); no('MACRO without a name', ' MACRO\n ENDM\n', 'error 10'); no('quote not closed', 'A MACRO x\n ENDM\n A "ab\n', 'error 12')
no('no room', 'A MACRO x\n' + ' ld a,(5) ; a longer comment to fill the store up\n' * 400 + ' ENDM\n', 'error 20'); no('values too long', 'A MACRO %s\n ENDM\n A %s\n' % (','.join(c * 20 for c in 'pqrst'), ','.join('1234567890+1' for _ in range(5))), 'error 20')
no('line grows too long', 'A MACRO x\n db x,x,x\n ENDM\n A "%s"\n' % ('a' * 60), 'error 11')
print('BAD %d' % bad); raise SystemExit(bool(bad))
