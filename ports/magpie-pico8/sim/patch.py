# patch.py: turns lua/ (plain Lua 5.2.4) into PICO-8's Lua: 16.16 numbers, its operators and short forms, cycle costs
import re
def sub(f,*prs):
    p='lua/'+f; s=open(p).read()
    for a,b in prs:
        assert s.count(a)==1,(f,s.count(a),a); s=s.replace(a,b)
    open(p,'w').write(s)
s=open('lua/luaconf.h').read()
s=s.replace('#define LUA_NUMBER_DOUBLE\n','#include "fix32.h"\n').replace('#define LUA_NUMBER	double','#define LUA_NUMBER	fix32').replace('#define LUAI_UACNUMBER	double','#define LUAI_UACNUMBER	fix32')
s=s.replace('#define lua_number2str(s,n)	sprintf((s), LUA_NUMBER_FMT, (n))','#define lua_number2str(s,n)	fx2str((s),(n))')
s=s.replace('#define luai_nummod(L,a,b)	((a) - l_mathop(floor)((a)/(b))*(b))','#define luai_nummod(L,a,b)	((a)%(b))').replace('(l_mathop(pow)(a,b))','(fix32(pow((double)(a),(double)(b))))')
s=re.sub(r'#define LUA_INTEGER\s+ptrdiff_t','#define LUA_INTEGER	long',s)
s=s.replace('#define luai_apicheck','#define luai_apicheck_unused') if 0 else s
open('lua/luaconf.h','w').write(s)
sub('llimits.h',('#if !defined(lua_unsigned2number)','#define luai_hashnum(i,n) ((i)=(int)((uint32_t)(n).b*2654435769u>>8))\n#define lua_unsigned2number(u) (lua_Number((unsigned)(u)))\n#if !defined(lua_unsigned2number)'))
s=open('lua/lobject.c').read()
i=s.index('static lua_Number readhexa'); j=s.index('#endif',i)
s=s[:i]+'''static lua_Number lua_strx2number (const char *s, char **endptr) {
  uint64_t r=0; int neg,fr=-1,n=0,bin; *endptr=(char*)s;
  while (lisspace(cast_uchar(*s))) s++;
  neg=isneg(&s); if(*s!='0')return 0; bin=(s[1]|32)=='b'; if(!bin&&(s[1]|32)!='x')return 0; s+=2;
  for(;;s++){ if(*s=='.'&&fr<0){fr=0;continue;} if(bin?*s!='0'&&*s!='1':!lisxdigit(cast_uchar(*s)))break; n++; int v=luaO_hexavalue(cast_uchar(*s)),w=bin?1:4;
    if(fr<0)r=r<<w|(uint64_t)v<<16; else{fr+=w; if(fr<=16)r|=(uint64_t)v<<(16-fr);} }
  if(!n)return 0; *endptr=(char*)s; return lua_Number::raw(neg?-(int64_t)r:(int64_t)r);
}

'''+s[j:]
s=s.replace('strpbrk(s, "xX")','(strpbrk(s, "xX") || ((s[0]==\'0\') && (s[1]|32)==\'b\'))').replace('*result = lua_str2number(s, &endptr);','*result = lua_Number(strtod(s, &endptr));')
s=s.replace('int luaO_str2d (','int fx2str(char*s,fix32 n){int k=sprintf(s,"%.4f",(double)n); while(s[k-1]==\'0\')k--; if(s[k-1]==\'.\')k--; s[k]=0; if(k==2&&s[0]==\'-\'&&s[1]==\'0\'){s[0]=\'0\';s[1]=0;k=1;} return k;}\nint luaO_str2d (')
open('lua/lobject.c','w').write(s)
B=['IDIV','BAND','BOR','BXOR','SHL','SHR','LSHR','ROTL','ROTR']; U=['BNOT','PEEK','PEEK2','PEEK4']
sub('lopcodes.h',(re.search(r'OP_EXTRAARG/\*.*\n',open('lua/lopcodes.h').read())[0],'OP_EXTRAARG,\n'+',\n'.join('OP_'+x for x in B+U)+'\n'),('(cast(int, OP_EXTRAARG) + 1)','(cast(int, OP_PEEK4) + 1)'))
sub('lopcodes.c',('  "EXTRAARG",','  "EXTRAARG",'+''.join('"%s",'%x for x in B+U)),(' ,opmode(0, 0, OpArgU, OpArgU, iAx)		/* OP_EXTRAARG */',' ,opmode(0, 0, OpArgU, OpArgU, iAx)\n'+' ,opmode(0, 1, OpArgK, OpArgK, iABC)\n'*len(B)+' ,opmode(0, 1, OpArgR, OpArgN, iABC)\n'*len(U)))
# lexer
sub('llex.h',('TK_NUMBER, TK_NAME, TK_STRING','TK_NUMBER, TK_NAME, TK_STRING,\n  TK_SHL, TK_SHR, TK_LSHR, TK_ROTL, TK_ROTR, TK_BXOR, TK_OPSET'),('  int linenumber;  /* input line counter */','  int linenumber;  /* input line counter */\n  int shortline;  /* line of a one-line if or while, 0 outside */'),('  TString *ts;\n','  TString *ts;\n') if 0 else ('} SemInfo;','} SemInfo;'))
s=open('lua/llex.c').read()
s=s.replace('"<number>", "<name>", "<string>"','"<number>", "<name>", "<string>", "<<", ">>", ">>>", "<<>", ">><", "^^", "op="')
def op(c,body): return "      case '%s': { next(ls); %s }\n"%(c,body)
OPS="static int opset(LexState*ls,SemInfo*si,int t){ if(ls->current=='='){next(ls);si->r=lua_Number(t);return TK_OPSET;} return t; }\n"
s=s.replace('static int llex (LexState *ls, SemInfo *seminfo) {',OPS+'static int llex (LexState *ls, SemInfo *seminfo) {')
s=s.replace("if (ls->current != '-') return '-';","if (ls->current != '-') return opset(ls,seminfo,'-');")
s=s.replace("        if (ls->current != '=') return '<';","        if (ls->current=='<'){next(ls); if(ls->current=='>'){next(ls);return opset(ls,seminfo,TK_ROTL);} return opset(ls,seminfo,TK_SHL);}\n        if (ls->current != '=') return '<';")
s=s.replace("        if (ls->current != '=') return '>';","        if (ls->current=='>'){next(ls); if(ls->current=='>'){next(ls);return opset(ls,seminfo,TK_LSHR);} if(ls->current=='<'){next(ls);return opset(ls,seminfo,TK_ROTR);} return opset(ls,seminfo,TK_SHR);}\n        if (ls->current != '=') return '>';")
s=s.replace("      case '~': {",''.join("      case '%s': { next(ls); return opset(ls,seminfo,'%s'); }\n"%(c,c) for c in ('+','*','/','%','&','|','\\\\'))+"      case '!': { next(ls); if(ls->current=='=')next(ls); return TK_NE; }\n      case '^': { next(ls); if(ls->current=='^'){next(ls);return opset(ls,seminfo,TK_BXOR);} return opset(ls,seminfo,'^'); }\n      case '~': {",1)
s=s.replace('            return TK_DOTS;   /* \'...\' */','            return TK_DOTS;') 
s=re.sub(r"else return TK_CONCAT;.*","else return opset(ls,seminfo,TK_CONCAT);",s)
s=s.replace('''          case 'z': {  /* zap''','''          case '*': c=1; goto read_save; case '#': c=2; goto read_save; case '-': c=3; goto read_save; case '|': c=4; goto read_save; case '+': c=5; goto read_save; case '^': c=6; goto read_save;
          case 'z': {  /* zap''')
s=s.replace('const char *expo = "Ee";\n  int first = ls->current;','int first = ls->current;')
s=s.replace('''  if (first == '0' && check_next(ls, "Xx"))  /* hexadecimal? */
    expo = "Pp";
  for (;;) {
    if (check_next(ls, expo))  /* exponent part? */
      check_next(ls, "+-");  /* optional exponent sign */
    if (lisxdigit(ls->current) || ls->current == '.')
      save_and_next(ls);
    else  break;
  }''','''  if (first == '0' && check_next(ls, "XxBb")) { while (lisxdigit(ls->current) || ls->current == '.') save_and_next(ls); }
  else while (lisdigit(ls->current) || ls->current == '.') { if(ls->current=='.'&&ls->z->n>0&&*ls->z->p=='.')break; save_and_next(ls); }''')
s=s.replace('  ls->linenumber = 1;','  ls->linenumber = 1; ls->shortline = 0;')
open('lua/llex.c','w').write(s)
# code generator
sub('lcode.h',('OPR_CONCAT,','OPR_CONCAT,\n  OPR_IDIV, OPR_BAND, OPR_BOR, OPR_BXOR, OPR_SHL, OPR_SHR, OPR_LSHR, OPR_ROTL, OPR_ROTR,'),('OPR_LEN, OPR_NOUNOPR','OPR_LEN, OPR_BNOT, OPR_PEEK, OPR_PEEK2, OPR_PEEK4, OPR_NOUNOPR'))
s=open('lua/lcode.c').read()
s=s.replace('  r = luaO_arith(op - OP_ADD + LUA_OPADD, e1->u.nval, e2->u.nval);','  if (op >= OP_IDIV) { if (op > OP_ROTR || (op == OP_IDIV && e2->u.nval == 0)) return 0; r = fxbit(op - OP_IDIV, e1->u.nval, e2->u.nval); }\n  else r = luaO_arith(op - OP_ADD + LUA_OPADD, e1->u.nval, e2->u.nval);')
s=s.replace('(op != OP_UNM && op != OP_LEN)','(op != OP_UNM && op != OP_LEN && op < OP_BNOT)')
s=s.replace('    case OPR_NOT: codenot(fs, e); break;','    case OPR_NOT: codenot(fs, e); break;\n    case OPR_BNOT: case OPR_PEEK: case OPR_PEEK2: case OPR_PEEK4: luaK_exp2anyreg(fs, e); codearith(fs, cast(OpCode, op - OPR_BNOT + OP_BNOT), e, &e2, line); break;')
b=''.join('case OPR_%s: '%x for x in B)
s=s.replace('    case OPR_MOD: case OPR_POW: {\n      if (!isnumeral(v))','    '+b+'\n    case OPR_MOD: case OPR_POW: {\n      if (!isnumeral(v))')
s=s.replace('    case OPR_EQ: case OPR_LT: case OPR_LE: {\n      codecomp','    '+b+'{\n      codearith(fs, cast(OpCode, op - OPR_IDIV + OP_IDIV), e1, e2, line);\n      break;\n    }\n    case OPR_EQ: case OPR_LT: case OPR_LE: {\n      codecomp')
# numbers are keyed by value, as in 5.2, but the constant table needs a real number test
open('lua/lcode.c','w').write(s)
# parser
s=open('lua/lparser.c').read()
s=s.replace("    case '#': return OPR_LEN;","    case '#': return OPR_LEN;\n    case '~': return OPR_BNOT; case '@': return OPR_PEEK; case '%': return OPR_PEEK2; case '$': return OPR_PEEK4;")
s=s.replace("    case TK_CONCAT: return OPR_CONCAT;","    case TK_CONCAT: return OPR_CONCAT;\n    case '\\\\': return OPR_IDIV; case '&': return OPR_BAND; case '|': return OPR_BOR; case TK_BXOR: return OPR_BXOR; case TK_SHL: return OPR_SHL; case TK_SHR: return OPR_SHR; case TK_LSHR: return OPR_LSHR; case TK_ROTL: return OPR_ROTL; case TK_ROTR: return OPR_ROTR;")
i=s.index('   {6, 6}, {6, 6}'); j=s.index('};',i)
s=s[:i]+'''   {10, 10}, {10, 10}, {11, 11}, {11, 11}, {11, 11}, {14, 13}, {9, 8},
   {11, 11}, {6, 6}, {4, 4}, {5, 5}, {7, 7}, {7, 7}, {7, 7}, {7, 7}, {7, 7},
   {3, 3}, {3, 3}, {3, 3}, {3, 3}, {3, 3}, {3, 3}, {2, 2}, {1, 1}
'''+s[j:]
s=s.replace('#define UNARY_PRIORITY	8','#define UNARY_PRIORITY	12')
s=s.replace('static int block_follow (LexState *ls, int withuntil) {','static int block_follow (LexState *ls, int withuntil) {\n  if (ls->shortline && ls->linenumber != ls->shortline) return 1;')
s=s.replace('  enterblock(fs, &bl, 0);\n  statlist(ls);\n  leaveblock(fs);\n}','  int sl = ls->shortline; ls->shortline = 0;\n  enterblock(fs, &bl, 0);\n  statlist(ls);\n  leaveblock(fs); ls->shortline = sl;\n}')
s=s.replace('  statlist(ls);\n  new_fs.f->lastlinedefined','  { int sl = ls->shortline; ls->shortline = 0; statlist(ls); ls->shortline = sl; }\n  new_fs.f->lastlinedefined')
s=s.replace('  luaX_next(ls);  /* skip REPEAT */\n  statlist(ls);','  luaX_next(ls);  /* skip REPEAT */\n  { int sl = ls->shortline; ls->shortline = 0; statlist(ls); ls->shortline = sl; }')
# one-line while
s=s.replace('  enterblock(fs, &bl, 1);\n  checknext(ls, TK_DO);\n  block(ls);\n  luaK_jumpto(fs, whileinit);','''  enterblock(fs, &bl, 1);
  if (paren && ls->t.token != TK_DO) {
    int sl = ls->shortline; BlockCnt b2; ls->shortline = paren;
    enterblock(fs, &b2, 0); statlist(ls); leaveblock(fs); ls->shortline = sl;
    luaK_jumpto(fs, whileinit); leaveblock(fs); luaK_patchtohere(fs, condexit); return;
  }
  checknext(ls, TK_DO);
  block(ls);
  luaK_jumpto(fs, whileinit);''').replace('  luaX_next(ls);  /* skip WHILE */','  int paren;\n  luaX_next(ls);  /* skip WHILE */\n  paren = ls->t.token == \'(\' ? ls->linenumber : 0;')
# one-line if: 1 when it was one
s=s.replace('static void test_then_block (LexState *ls, int *escapelist) {','static int test_then_block (LexState *ls, int *escapelist) {')
s=s.replace('  luaX_next(ls);  /* skip IF or ELSEIF */\n  expr(ls, &v);  /* read condition */\n  checknext(ls, TK_THEN);','  int paren, sh = 0, sl = ls->shortline;\n  luaX_next(ls);  /* skip IF or ELSEIF */\n  paren = ls->t.token == \'(\' ? ls->linenumber : 0;\n  expr(ls, &v);  /* read condition */\n  if (paren && ls->t.token != TK_THEN) { sh = 1; ls->shortline = paren; }\n  else { ls->shortline = 0; checknext(ls, TK_THEN); }')
s=s.replace('      leaveblock(fs);\n      return;  /* and that is it */','      leaveblock(fs); ls->shortline = sh ? paren : sl;\n      return sh;  /* and that is it */')
s=s.replace('  leaveblock(fs);\n  if (ls->t.token == TK_ELSE ||\n      ls->t.token == TK_ELSEIF)','  leaveblock(fs);\n  if ((ls->t.token == TK_ELSE && !(sh && ls->linenumber != paren)) ||\n      (ls->t.token == TK_ELSEIF && !(sh && ls->linenumber != paren)))')
s=s.replace('  luaK_patchtohere(fs, jf);\n}','  luaK_patchtohere(fs, jf); if (!sh) ls->shortline = sl;\n  return sh;\n}')
s=s.replace('  test_then_block(ls, &escapelist);  /* IF cond THEN block */','''  int sl = ls->shortline;
  if (test_then_block(ls, &escapelist)) {  /* one line */
    while (ls->t.token == TK_ELSEIF && ls->linenumber == ls->shortline) {  /* its end is the one of the line */
      int l = ls->shortline; test_then_block(ls, &escapelist); ls->shortline = l; }
    if (ls->t.token == TK_ELSE && ls->linenumber == ls->shortline) { BlockCnt bl; luaX_next(ls); enterblock(fs, &bl, 0); statlist(ls); leaveblock(fs); }
    ls->shortline = sl; luaK_patchtohere(fs, escapelist); return;
  }''')
s=s.replace('static void exprstat (LexState *ls) {','''static void opset (LexState *ls, expdesc *v) {  /* a op= b */
  FuncState *fs = ls->fs; BinOpr op = getbinopr(int(ls->t.seminfo.r)); int line = ls->linenumber;
  expdesc a = *v, b; int na = fs->nactvar;
  luaX_next(ls);
  if (a.k == VINDEXED) { fs->nactvar = fs->freereg; luaK_dischargevars(fs, &a); fs->nactvar = na; }  /* keeps the table and index for the store */
  luaK_infix(fs, op, &a); expr(ls, &b); luaK_posfix(fs, op, &a, &b, line);
  luaK_storevar(fs, v, &a);
}


static void exprstat (LexState *ls) {''')
s=s.replace('''  if (ls->t.token == '=' || ls->t.token == ',') { /* stat''','''  if (ls->t.token == TK_OPSET) opset(ls, &v.v);
  else if (ls->t.token == '=' || ls->t.token == ',') { /* stat''')
open('lua/lparser.c','w').write(s)
# machine
s=open('lua/lvm.c').read()
C=dict(MOVE=1,LOADK=1,ADD=1,SUB=1,UNM=1,POW=18,JMP=2,TFORCALL=2,TFORLOOP=0,EXTRAARG=0,**{x:1 for x in B[1:]+U})
import subprocess
ops=re.findall(r'^\s*"(\w+)",?',open('lua/lopcodes.c').read(),re.M)
ops=re.findall(r'"([A-Z0-9]+)"',open('lua/lopcodes.c').read().split('NULL')[0])
s=s.replace('void luaV_execute (lua_State *L) {','''extern "C++" { long long p8_cost=0; extern uint8_t p8_ram[]; }
static const unsigned char COST[]={%s};
static inline fix32 pk(uint32_t a,int n){a&=0xffff; int32_t v=0; for(int i=0;i<n;i++)v|=(uint32_t)p8_ram[(a+i)&0xffff]<<(i*8); return fix32::raw(n==1?v<<16:n==2?(int64_t)(int32_t)((uint32_t)v<<16):v);}
#define toN(o) (ttisnumber(o)?nvalue(o):(luaV_tonumber(o,&tmpn)?nvalue(luaV_tonumber(o,&tmpn)):(luaG_typeerror(L,o,"do arithmetic on"),fix32(0))))
void luaV_execute (lua_State *L) {'''%','.join(str(C.get(o,2)) for o in ops))
s=s.replace('    Instruction i = *(ci->u.l.savedpc++);\n    StkId ra;','    Instruction i = *(ci->u.l.savedpc++);\n    StkId ra; TValue tmpn; p8_cost+=COST[GET_OPCODE(i)];')
s=s.replace('      vmcase(OP_EXTRAARG,',''.join('      case OP_%s: { TValue*rb=RKB(i),*rc=RKC(i); fix32 x=toN(rb),y=toN(rc); setnvalue(ra,fxbit(%d,x,y)); } break;\n'%(x,i) for i,x in enumerate(B))+'      case OP_BNOT: { fix32 x=toN(RB(i)); setnvalue(ra,fix32::raw(~x.b)); } break;\n'+''.join('      case OP_%s: { fix32 x=toN(RB(i)); setnvalue(ra,pk(x.b>>16,%d)); } break;\n'%(x,n) for x,n in(('PEEK',1),('PEEK2',2),('PEEK4',4)))+'      vmcase(OP_EXTRAARG,')
open('lua/lvm.c','w').write(s)
s=open('lua/lstrlib.c').read(); s=s.replace('(unsigned LUA_INTFRM_T)n','(unsigned LUA_INTFRM_T)(double)n').replace('(LUA_INTFRM_T)n','(LUA_INTFRM_T)(double)n'); open('lua/lstrlib.c','w').write(s)
sub('linit.c',*[(re.search(r'.*%s.*\n'%x,open('lua/linit.c').read())[0],'') for x in('luaopen_package','luaopen_io','luaopen_os','luaopen_bit32','luaopen_math')])
