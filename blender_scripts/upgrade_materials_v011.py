"""Original, tileable procedural materials. No external assets required."""
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
P=Path(__file__).resolve().parents[1]/'assets/asylum_v04/textures'
S=512
Y,X=np.mgrid[:S,:S].astype(np.float32)/S

def noise(rng,n):
    a=rng.random((n,n),dtype=np.float32)
    # Periodic bilinear interpolation: no discontinuity at the tile edge.
    x=X*n;y=Y*n;ix=x.astype(int);iy=y.astype(int);fx=x-ix;fy=y-iy
    fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy)
    return (a[iy%n,ix%n]*(1-fx)+a[iy%n,(ix+1)%n]*fx)*(1-fy)+(a[(iy+1)%n,ix%n]*(1-fx)+a[(iy+1)%n,(ix+1)%n]*fx)*fy

def save(name,c,h,strength=3):
    Image.fromarray(np.uint8(np.clip(c,0,255))).save(P/f'tex_asylum_{name}.png',compress_level=2)
    # D3D tangent-space convention: texture V increases down the image.
    dx=(np.roll(h,-1,1)-np.roll(h,1,1))*strength
    dy=(np.roll(h,-1,0)-np.roll(h,1,0))*strength
    v=np.stack([-dx,-dy,np.ones_like(h)],axis=-1);v/=np.linalg.norm(v,axis=-1,keepdims=True)
    Image.fromarray(np.uint8(np.clip(v*.5+.5,0,1)*255)).save(P/f'tex_asylum_{name}_normal.png',compress_level=2)

def material(name,seed,base,kind):
    r=np.random.default_rng(seed);a=noise(r,5);b=noise(r,23);c=noise(r,81);d=noise(r,230);e=r.normal(0,1.3,(S,S))
    h=.5+.09*b+.06*c+.035*d; shade=(a-.5)*16+(b-.5)*11+(c-.5)*6+(d-.5)*5+e
    color=np.array(base,dtype=float)[None,None,:]+shade[:,:,None]
    if kind=='plaster':
        # Broad chipped paint areas, not mottled random circles.
        edge=a*.65+b*.25+c*.10; mask=np.clip((edge-.68)*25,0,1)
        underlying=np.array([126,113,96])+((b-.5)*18+(c-.5)*12)[:,:,None]
        color=color*(1-mask[:,:,None])+underlying*mask[:,:,None]
        h-=mask*.12
        stains=np.clip((noise(r,7)*.7+noise(r,48)*.3-.58)*2,0,.65)
        color-=stains[:,:,None]*np.array([29,26,19])
    elif kind=='tile':
        # Four 25cm tiles per metre; subtle glaze variation and recessed grout.
        n=4; ix=np.minimum((X*n).astype(int),n-1);iy=np.minimum((Y*n).astype(int),n-1)
        variation=r.uniform(-11,11,(n,n))[iy,ix]; edge=np.minimum(np.minimum((X*n)%1,1-(X*n)%1),np.minimum((Y*n)%1,1-(Y*n)%1))
        grout=np.clip((.017-edge)*180,0,1); color+=variation[:,:,None]
        color=color*(1-grout[:,:,None])+np.array([69,67,59])*grout[:,:,None]
        h=.55+.025*c-.27*grout
    elif kind=='wood':
        grain=np.sin((X+noise(r,10)*.018)*np.pi*170)+np.sin((X+noise(r,27)*.008)*np.pi*390)*.32
        color+=grain[:,:,None]*4;h+=grain*.035
        seam=np.clip((.006-np.minimum((X*4)%1,1-(X*4)%1))*170,0,1)
        color-=seam[:,:,None]*35;h-=seam*.1
    elif kind=='metal':
        rust=np.clip((a*.55+b*.30+c*.15-.58)*5,0,1)
        color=color*(1-rust[:,:,None])+np.array([105,66,42])*rust[:,:,None];h+=rust*.06
    elif kind=='ceiling':
        edge=np.minimum(np.minimum((X*2)%1,1-(X*2)%1),np.minimum((Y*2)%1,1-(Y*2)%1))
        seam=np.clip((.008-edge)*180,0,1);color-=seam[:,:,None]*40;h-=seam*.1
    save(name,color,h,3)

for i,(name,base,kind) in enumerate([
 ('wardwall',(173,174,157),'plaster'),('plaster',(167,162,147),'plaster'),('concrete',(130,126,115),'plaster'),('floor_tile',(124,122,107),'tile'),('medical_tile',(173,178,170),'tile'),('ceiling',(151,149,137),'ceiling'),('door',(116,83,56),'wood'),('wood',(110,85,58),'wood'),('office',(100,80,56),'wood'),('metal',(109,117,112),'metal'),('rust',(103,72,48),'metal')]):
    S=1024 if i<6 else 512
    Y,X=np.mgrid[:S,:S].astype(np.float32)/S
    material(name,71+i,base,kind)
print('Generated 11 albedo + 11 normal maps.')
