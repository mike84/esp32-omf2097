"""Pack the owner's DOS assets for the cabinet. Format references: OpenOMF src/formats."""
import struct,zipfile,sys,re,io
from pathlib import Path
out=Path('build/omf')
out.mkdir(exist_ok=True,parents=True)
z=zipfile.ZipFile(sys.argv[1])
def asset(name):return z.read('One Must Fall 2097/'+name)
class Reader(io.BytesIO):
 def u(self,fmt):
    return struct.unpack('<'+fmt,self.read(struct.calcsize('<'+fmt)))
 def b(self):return self.u('B')[0]
 def string(self,nul=0):
    return self.read(self.u('H')[0]+nul).rstrip(b'\0').decode('latin1')
 def anim(self):
    x,y,_,nc,ns=self.u('hhIHB')
    coords=[]
    for _ in range(nc):
        a,b=self.u('HH')
        coords.append((((a&1023)^512)-512,((b&1023)^512)-512,b>>10))
    script=self.string(1)
    extra=[self.string(1) for _ in range(self.b())]
    frames=[]
    for _ in range(ns):
        n,dx,dy,w,h,index,missing=self.u('HhhHHBB')
        if not missing:self.bank[index]=self.read(n)
        frames.append((dx,dy,w,h,self.bank.get(index,b'')))
    return x,y,coords,script,frames,extra
def fighter(i):
 r=Reader(asset('FIGHTR%d.AF'%i));r.bank={}
 hdr=r.u('HHiBHiiiiBB')
 moves={}
 while (no:=r.b())<70:
    anim=r.anim()
    info=r.read(21)
    name=r.read(21).split(b'\0')[0].decode('latin1')
    footer=r.string()
    moves[no]=(name,info,anim,footer)
 return hdr,moves,r.read(30)
def arena(i):
 r=Reader(asset(i+'.BK' if isinstance(i,str) else 'ARENA%d.BK'%i));r.bank={}
 _,_,w,h=r.u('IBHH');assert (w,h)==(320,200)
 anims={}
 while True:
    off,no=r.u('IB')
    if no>=50:break
    info=r.read(7);r.string()
    anims[no]=(info,r.anim())
 bg=r.read(w*h);count=r.b();pal=r.read(768)
 return bg,pal,anims
