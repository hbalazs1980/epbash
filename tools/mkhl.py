#!/usr/bin/env python3
"""src/hlw.inc: the words which less and mcdiff show in bold (hl.c), for every first letter the rest of its words. python3 tools/mkhl.py > src/hlw.inc"""
W = {
 'bas': "ALLOCATE ASK AUTO CALL CAPTURE CASE CAUSE CLEAR CLOSE CODE CONTINUE COPY DATA DEF DELETE DIM DISPLAY DO CHAIN EDIT ELSE END ENVELOPE EXIT FOR GOSUB GOTO GRAPHICS HANDLER IMAGE IF INPUT LET LINE LIST "
        "LOAD LOOP MERGE NEW NEXT NUMERIC OPEN OPTION OK OUT PLOT POKE SPOKE PRINT PROGRAM RANDOMIZE READ REDIRECT REM RENUMBER RESTORE RETRY RETURN RUN SAVE SELECT SET SOUND START STOP INFO STRING TEXT TOGGLE "
        "TRACE TYPE VERIFY WHEN LLIST LPRINT EXT GET FLUSH LOOK PING DATE TIME WAIT ON TO STEP THEN WHILE UNTIL AND OR NOT USING AT PROMPT EXCEPTION USE MOD BAND BOR IN FROM ACCESS",
 'asm': "LD JP JR DJNZ CALL RET RST INC DEC PUSH POP EX ADD ADC SUB SBC AND XOR OR CP NOP HALT DI EI EXX CCF SCF CPL DAA RLCA RRCA RLA RRA NEG RETN RETI RRD RLD LDI CPI INI OUTI LDD CPD IND OUTD LDIR CPIR INIR "
        "OTIR LDDR CPDR INDR OTDR RLC RRC RL RR SLA SRA SLL SRL BIT RES SET IN OUT IM EXOS ORG EQU DB DEFB DM DEFM DW DEFW DS DEFS END INCLUDE INCBIN",
 'sh': "if then else elif fi for while until do done case esac in function select return break continue exit local declare export readonly shift trap eval exec source set unset read time",
}
print('/* made by tools/mkhl.py */')
for k, t in W.items():
    d = {}
    for w in sorted(set(t.split())): d.setdefault(w[0].upper(), []).append(w[1:])
    print('static cc *const w_%s[26] = {' % k)
    print(',\n'.join('  ' + ('"%s\\n"' % '\\n'.join(d[c]) if c in d else '0') for c in map(chr, range(65, 91))) + ' };')
