# score.py <judge folder> <try output> ...: gain of every variant over the static play, by tiles in the bag
import sys,glob,re,numpy as np,os
sys.argv,A=[sys.argv[0]],sys.argv[1:]
src=open('an.py').read().split('D=[]')[0]; os.chdir(A[0]); exec(src); os.chdir(os.path.dirname(os.path.abspath(__file__)))
R={}
for f in glob.glob(A[1]+'_*.txt'):
    for l in open(f):
        p=l.rstrip('\n').split('|')
        if p[0]!='T' or int(p[1]) not in J: continue
        j=J[int(p[1])]; b=int(p[2]); 
        if p[3] not in j: continue
        for x in p[4:]:
            v,m,t=x.split(';')
            for g in ((b,) if b<3 else ('3-5' if b<6 else '6-8',)): R.setdefault((g,v),[]).append((j[m][0]-j[p[3]][0],j[m][1]-j[p[3]][1],float(t)) if m in j else (np.nan,np.nan,float(t)))
for k in sorted(R,key=str): r=np.array(R[k]); n=len(r); print(k,'n',n,'unjudged',int(np.isnan(r[:,0]).sum()),'wp %+.2f (%.2f) eq %+.2f (%.2f) time %.0f max %.0f'%(np.nanmean(r[:,0]),np.nanstd(r[:,0])/n**.5,np.nanmean(r[:,1]),np.nanstd(r[:,1])/n**.5,r[:,2].mean(),r[:,2].max()))
