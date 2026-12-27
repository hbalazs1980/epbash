10 ! Szorzotabla
20 INPUT PROMPT "Melyik szam? ":N
30 LET S=0
40 FOR I=1 TO 5
50 PRINT I;"x";N;"=";I*N
60 LET S=S+I*N
70 NEXT
80 PRINT "Osszesen:";S
