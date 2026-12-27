"""detect.py: what an in-between shows that neither real picture beside it has nearby, and what both have and it lacks.
As a program: detect.py REEL prints each picture's score (pictures alternate in-between, real)."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import maximum_filter, minimum_filter, uniform_filter
R=11; TOL=40
def load(p,size=(640,360)): return np.asarray(Image.open(p).convert("RGB").resize(size,Image.BILINEAR),dtype=np.int16)
def env(a): 
    k=(2*R+1,2*R+1,1); return minimum_filter(a,k),maximum_filter(a,k)
def outside(x,lo,hi):
    """pixels of x outside the window range, as a map of blobs"""
    d=np.maximum(lo-x,x-hi).max(axis=2); m=(d>TOL).astype(np.float32); return uniform_filter(m,7)>0.5
def judge(a,b,c,ea,eb,ec):
    lo=np.minimum(ea[0],ec[0]); hi=np.maximum(ea[1],ec[1])
    extra=outside(b,lo,hi); gone=outside(a,*eb)&outside(c,*eb)
    return extra,gone
def box(m):
    y,x=np.nonzero(m); return (int(x.min()),int(y.min()),int(x.max()),int(y.max())) if len(x) else None
if __name__=="__main__":
    p=sorted(Path(sys.argv[1]).glob("*.png")); f=[load(q) for q in p]; e=[env(x) for x in f]
    for i in range(1,len(p)-1):
        x,g=judge(f[i-1],f[i],f[i+1],e[i-1],e[i],e[i+1])
        if x.sum()>30 or g.sum()>30: print(p[i].stem,"extra",int(x.sum()),box(x),"gone",int(g.sum()),box(g))
