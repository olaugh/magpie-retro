# sims.sh PLIES EVERY: a simulation with each search
cd /private/tmp/claude-501/twoway68/w; export SIM=C/sim.c; F="-DSIMS=$2 -DSIMPLIES=$1"; P=T_CSW24.pos; S="-st -m 2048"
(zsh one.sh ../snap3 Sbase$1 CSW24 "$F" "$S" $P; zsh gen.sh Sgad$1 CSW24 "-st -m 8192" $P "$F") >/dev/null 2>&1 &
(PRES=5400 zsh two.sh Stwo$1 CSW24 CSW24.g2 "$F" "$S -p b_Stwo$1/p.sym" $P; PRES=21600 zsh two.sh Sbig$1 CSW24 CSW24.g1 "-DONEWAY $F" "$S" $P;PRES=5400 zsh two.sh Sone$1 CSW24 CSW24.g1 "-DONEWAY $F" "$S" $P) >/dev/null 2>&1; wait
for n in Sbase Sone Sbig Stwo Sgad; do awk -v n=$n$1 '/^S /{c++;t+=$3;w=w" "$5; if($3>m)m=$3} END{printf "%s positions %d mean %.3f s an iteration, worst %.3f\n",n,c,t/c/8e6,m/8e6}' b_$n$1/out; done
python3 -I - $1 <<'Y'
import sys
R=lambda n:[l.split() for l in open(f'b_{n}{sys.argv[1]}/out') if l[0]=='S']
b=R('Sbase')
for n in ('Sone','Sbig','Stwo','Sgad'):
    x=R(n); print(n,'same wins in',sum(p[4]==q[4] for p,q in zip(b,x)),'of',len(b))
Y
