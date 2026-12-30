100 ! PRIMEK.BAS: primszamok 10000-ig (Eratosztenesz szitaja)
110 ! BASIC-ben:  basic primek.bas     leforditva:  basc -r primek.bas
120 NUMERIC S(5000)
130 DEF MP=60*VAL(TIME$(4:5))+VAL(TIME$(7:8))
140 CLEAR SCREEN
150 PRINT "Primszamok 10000-ig..."
160 LET T=MP
170 FOR I=1 TO 4999
180   LET S(I)=0
190 NEXT I
200 LET DB=1
210 FOR I=1 TO 4999
220   IF S(I)=0 THEN
230     LET P=2*I+1
240     LET DB=DB+1
250     LET UTOLSO=P
260     FOR K=I+P TO 4999 STEP P
270       LET S(K)=1
280     NEXT K
290   END IF
300 NEXT I
310 LET T=MP-T
320 IF T<0 THEN LET T=T+3600
330 PRINT "Darab:";DB
340 PRINT "A legnagyobb:";UTOLSO
350 PRINT "Ido:";T;"masodperc"
360 END
