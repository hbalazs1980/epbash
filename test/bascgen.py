import random,sys
def prog(seed):
    r=random.Random(seed*7+1); C=r.choice; R=r.randrange
    lab=[0]; out=[]; subs=[]; lv=[0]
    N=['A','B','C','D']; S=['A$','B$','C$']
    def n(d=1):
        k=R(16)
        if d<=0 or k<4: return C(N+[str(R(-9,30)),str(R(0,100)),'%.2f'%(r.random()*20)])
        if k<8: return n(d-1)+C('+-*')+'('+n(d-1)+')'
        if k==8: return 'M(%d)'%R(0,6)
        if k==9: return 'K(%d,%d)'%(R(0,3),R(0,4))
        if k==10: return 'FA(%s)'%n(d-1)
        if k==11: return 'FB(%s,%s)'%(n(0),s(0))
        if k==12: return 'LEN(%s)'%s(d-1)
        if k==13: return 'ORD(%s&"x")'%s(0)
        if k==14: return 'VAL("%s")'%C(['12',' 7','1E3','.5','-4','12ab'])
        return C(['INT','ABS','SGN'])+'(%s)'%n(d-1)
    def s(d=1):
        k=R(12)
        if d<=0 or k<4: return C(S+['"q%d"'%R(99),'""','"Alma"'])
        if k<6: return s(d-1)+'&'+s(d-1)
        if k==6: return 'T$(%d)'%R(0,4)
        if k==7: return 'FS$(%s,%d)'%(s(0),R(0,4))
        if k==8: return 'WORD$(%d)'%(R(65,90)*256+R(65,90))
        if k==9: return 'HEX$("%s")'%C(['41','4142','7A,43','1'])
        if k==10: return C(S)+'(%s:%s)'%(C(['1','2','3']),C(['','4','9']))
        return 'STR$(%s)'%n(d-1)
    def cond():
        a=C(['%s%s%s'%(n(),C(['=','<','>','<>','<=','>=']),n()),'%s%s%s'%(s(),C(['=','<','>','<>']),s())])
        return a if R(4) else '(%s) %s (%s<%s)'%(a,C(['AND','OR']),n(0),n(0))
    def P(x): out.append('PRINT £1:'+x)
    def st(d):
        k=R(26)
        if k<4: P(C([n(2),s(2),'%s;%s'%(n(),n()),'%s,%s'%(n(0),s(0)),'TAB(%d);%s'%(R(1,12),s(0)),n()+';']))
        elif k<7: out.append('LET %s=%s'%(C(N+['M(%d)'%R(0,6),'K(%d,%d)'%(R(0,3),R(0,4))]),n(2)))
        elif k<9: out.append('LET %s=%s'%(C(S+['T$(%d)'%R(0,4)]),s(1)))
        elif k==9: P('%s(%d:%d)'%(C(S),R(1,4),R(0,5)))
        elif k==10 and d: 
            lv[0]+=1; v='I%d'%lv[0]; out.append('FOR %s=%s TO %s%s'%(v,R(-3,4),R(-3,6),C(['',' STEP %s'%C(['2','-1','.5','1.5'])]))); P(v+';'); bl(d-1)
            if R(4)==0: out.append('IF %s>2 THEN EXIT FOR'%v)
            out.append('NEXT %s'%v); lv[0]-=0
        elif k in(11,12) and d:
            out.append('IF %s THEN'%cond()); bl(d-1)
            for _ in range(R(2)): out.append('ELSE IF %s THEN'%cond()); bl(d-1)
            if R(2): out.append('ELSE'); bl(d-1)
            out.append('END IF')
        elif k==13 and d:
            lv[0]+=1; v='L%d'%lv[0]; out.append('LET %s=0'%v); w=R(3)
            out.append('DO'+('' if w else ' WHILE %s<%d'%(v,R(1,4)))); out.append('LET %s=%s+1'%(v,v)); bl(d-1)
            if R(3)==0: out.append('IF %s THEN EXIT DO'%cond())
            out.append('LOOP'+(' UNTIL %s>=%d'%(v,R(1,4)) if w else ''))
        elif k==14 and d:
            out.append('SELECT CASE %s'%n(1))
            for _ in range(R(1,4)): out.append('CASE '+','.join(C([str(R(-5,30)),'%d TO %d'%(R(-9,5),R(5,40)),'IS %s%d'%(C(['>','<','>=']),R(0,30))]) for _ in range(R(1,3)))); bl(d-1)
            out.append('CASE ELSE'); bl(d-1); out.append('END SELECT')
        elif k==15 and d:
            out.append('SELECT CASE %s'%s(1)); out.append('CASE "q1","Alma"'); bl(d-1); out.append('CASE "a" TO "m"'); bl(d-1); out.append('CASE ELSE'); bl(d-1); out.append('END SELECT')
        elif k==16: lab[0]+=1; subs.append(lab[0]); out.append('GOSUB @%d'%lab[0])
        elif k==17: out.append('CALL %s(%s,%s)'%('PR',C(N),n(0)))
        elif k==18: out.append('READ %s,%s'%(C(N),C(S))); 
        elif k==19: out.append('RESTORE')
        elif k==20: out.append('PRINT £1,USING "%s":%s'%(C(['###.##','-####','%%%.#','$###','+##.###','>#####','#,###,###']),n(1)))
        elif k==21: out.append(C(['CAUSE EXCEPTION %d'%R(1,2000),'LET A=1/0','LET A=M(9)','LET A=SQR(-1)','LET A=VAL("x")']))
        elif k==22 and d:
            out.append('WHEN EXCEPTION USE H%d'%R(1,4)); bl(d-1); out.append('END WHEN')
        elif k==23: out.append('IF %s THEN %s'%(cond(),C(['LET A=1','PRINT £1:"igen"','LET A$="z"'])))
        elif k==24: out.append('ON %d GOSUB @%d,@%d'%(R(1,3),0,0)) if 0 else P('UBOUND(M);LBOUND(M);LEN(T$(1));MAXLEN(A$)')
        else: P('MAX(%s,%s);MIN(%s,%s);MOD(%s,7);ROUND(%s,1)'%(n(0),n(0),n(0),n(0),n(0),n(0)))
    def bl(d):
        for _ in range(R(1,4)): st(d)
    out+=['NUMERIC M(6),K(3,4)','STRING T$(4)*12,A$*30,B$*30,C$*30']
    out+=['LET %s=%d'%(v,R(-20,50)) for v in N]+['LET %s="%s"'%(v,C(['egy','kettő'.replace('ő','o'),'Alma','x y z'])) for v in S]
    out+=['FOR I=0 TO 6','LET M(I)=I*%d'%R(1,9),'NEXT I','FOR I=0 TO 3','FOR J=0 TO 4','LET K(I,J)=I*10+J','NEXT J','NEXT I','FOR I=0 TO 4','LET T$(I)="t"&STR$(I)','NEXT I']
    out.append('WHEN EXCEPTION USE H1')
    for _ in range(R(5,11)): st(3)
    out.append('END WHEN'); out.append('GOTO @999')
    i=0
    while i<len(subs): out.append('@%d REM'%subs[i]); [st(0) for _ in range(2)]; out.append('RETURN'); i+=1
    out+=['DEF FA(X)=X*2+1','DEF FB(X,X$)','LET FB=X+LEN(X$)','IF X>5 THEN EXIT DEF','LET FB=X-1','END DEF','DEF FS$(X$,Q)','NUMERIC W','LET FS$=""','LET W=Q','IF W>0 THEN LET FS$=X$(1:1)&FS$(X$,W-1)','END DEF',
      'DEF PR(REF Y,Z)','PRINT £1:"PR";Y;Z','LET Y=Z+1','END DEF',
      'HANDLER H1','PRINT £1:"H1";EXTYPE','CONTINUE','END HANDLER','HANDLER H2','PRINT £1:"H2";EXTYPE;EXLINE>0','EXIT HANDLER','END HANDLER','HANDLER H3','PRINT £1:"H3"','CONTINUE','END HANDLER',
      'DATA 1,egy,2,"ket,to",3.5,harom,-4,"",5,ot,6, hat ,7,het','@999 REM']
    # line numbers and labels
    L=[]; m={}; q=100
    for l in out:
        if l[0]=='@': a,l=l.split(' ',1); m[a]=q
        L.append([q,l]); q+=5
    t=''
    for q,l in L:
        import re
        t+='%d %s\n'%(q,re.sub(r'@\d+',lambda x:str(m.get(x[0],100)),l))
    return t
a,b=int(sys.argv[1]),int(sys.argv[2])
open(sys.argv[3],'w').write('---\n'.join(prog(x) for x in range(a,b)))
