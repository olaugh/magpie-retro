"""bothlex.py IN OUT: engine68.c with the values of a nearly empty bag of both lexica (its pegadj, chosen there by DICT_CSW24 when it is compiled), taken by `lex` (0 NWL23, 1 CSW24) with -DBOTHLEX"""
import re,sys
s=open(sys.argv[1]).read()
m=re.search(r'#ifdef DICT_CSW24\n(static const s8 pegadj\[13\] = .*;)\n#else\n(static const s8 pegadj\[13\] = .*;)\n#endif\n',s)
if not m or s.count('pegadj[')!=3: sys.exit('bothlex.py: engine.c is not as it was: look at pegadj again')
s=s.replace(m[0],'#ifdef BOTHLEX\nextern u8 lex; '+m[1].replace('pegadj','peg_c')+' '+m[2].replace('pegadj','peg_n')+'\n#define pegadj (lex ? peg_c : peg_n)\n#else\n'+m[0]+'#endif\n')
open(sys.argv[2],'w').write(s)
