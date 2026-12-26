# canon.py IN OUT: engine.c or engine86.c for host/check.sh, with one order among plays of the same value; both engines then have to give the same plays byte for byte
import sys
s=open(sys.argv[1]).read()
a="if (ntop < wanted) ntop++; for (i = ntop - 1; i && top[i - 1].eq < q->eq; i--) top[i] = top[i - 1]; top[i] = *q; if (ntop == wanted) thresh = top[ntop - 1].eq;"
b="""if (ntop == wanted && !better(q, &top[ntop - 1])) return; if (ntop < wanted) ntop++; for (i = ntop - 1; i && better(q, &top[i - 1]); i--) top[i] = top[i - 1]; top[i] = *q; if (ntop == wanted) thresh = top[ntop - 1].eq - 1;"""
assert s.count(a)==1; s=s.replace(a,b)
k="static void place(Play *q) {"; assert s.count(k)==1
s=s.replace(k,"/* among equals: the same order in both engines */\nstatic u8 better(const Play *a, const Play *b) { return a->eq != b->eq ? a->eq > b->eq : memcmp(&a->sq, &b->sq, 20) < 0; }\n"+k)
open(sys.argv[2],'w').write("#include <string.h>\n"+s)
