"""EAGE 0.1.3: original procedural albedo + normal textures (Pillow, numpy)."""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
P=Path(__file__).resolve().parents[1]/'assets/asylum_v04/textures'

def material(name,seed,base,kind,size=1024):
    rng=np.random.default_rng(seed)
    Y,X=np.mgrid[:size,:size].astype(np.float32)/size
    def noise(n):
        a=rng.random((n,n),dtype=np.float32);x=X*n;y=Y*n;ix=x.astype(int);iy=y.astype(int);fx=x-ix;fy=y-iy;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy)
        return (a[iy%n,ix%n]*(1-fx)+a[iy%n,(ix+1)%n]*fx)*(1-fy)+(a[(iy+1)%n,ix%n]*(1-fx)+a[(iy+1)%n,(ix+1)%n]*fx)*fy
    a,b,c,d,e=[noise(n) for n in (4,13,39,113,281)]
    h=.5+.09*b+.05*c+.024*d+.015*e
    color=np.array(base,dtype=np.float32)[None,None,:]+((a-.5)*24+(b-.5)*20+(c-.5)*12+(d-.5)*8+(e-.5)*5)[:,:,None]
    def blend(t,mask):
        nonlocal color
        color=color*(1-mask[:,:,None])+np.asarray(t,dtype=np.float32)*mask[:,:,None]
    if kind in ('paint','ruin','concrete'):
        field=.48*a+.30*b+.15*c+.07*d;threshold={'paint':.65,'ruin':.53,'concrete':.72}[kind]
        exposed=np.clip((field-threshold)*55,0,1)
        substrate=np.array([109,94,79],np.float32)+((b-.5)*32+(d-.5)*16)[:,:,None]
        if kind=='ruin':
            yy=Y*8;xx=X*4+np.floor(yy)%2*.5
            mortar=np.minimum(np.minimum(xx%1,1-xx%1),np.minimum(yy%1,1-yy%1));seam=np.clip((.055-mortar)*95,0,1)
            brick=np.array([116,67,48],np.float32)+((b-.5)*30+(e-.5)*16)[:,:,None]
            substrate=brick*(1-seam[:,:,None])+np.array([115,110,95])*seam[:,:,None];h-=exposed*seam*.1
        blend(substrate,exposed);h-=exposed*.13
        drip=np.clip((noise(8)*.55+noise(37)*.45-.53)*2.1,0,.60);blend((64,63,47),drip*.72)
        crack=np.clip((.018-np.abs(b*.7+c*.3-.47))*85,0,1)*np.clip((a-.54)*5,0,1);blend((68,64,55),crack*.62);h-=crack*.08
    elif kind=='brick':
        yy=Y*8;xx=X*4+(np.floor(yy)%2)*.5;iy=np.floor(yy).astype(int);ix=np.floor(xx).astype(int)%4
        color+=rng.uniform(-18,18,(8,4))[iy,ix][:,:,None]
        edge=np.minimum(np.minimum(xx%1,1-xx%1),np.minimum(yy%1,1-yy%1))+.025*(d-.5);mortar=np.clip((.045-edge)*100,0,1)
        blend((109,104,89),mortar);h-=.25*mortar;blend((69,64,51),np.clip((a*.55+b*.45-.58)*3,0,.65))
    elif kind=='tile':
        n=4;ix=(X*n).astype(int);iy=(Y*n).astype(int);color+=rng.uniform(-13,13,(n,n))[iy,ix][:,:,None]
        edge=np.minimum(np.minimum((X*n)%1,1-(X*n)%1),np.minimum((Y*n)%1,1-(Y*n)%1));grout=np.clip((.019-edge)*130,0,1);blend((67,65,56),grout);h-=.24*grout
        blend((67,61,44),np.clip((a*.7+b*.3-.54)*2,0,.5))
    elif kind=='lino':
        blend((151,148,123),np.clip((e-.65)*4,0,1)*.55);blend((75,71,55),np.clip((b*.5+a*.5-.55)*2,0,.45))
        seam=np.clip((.004-np.minimum(Y%1,1-Y%1))*350,0,1);blend((69,66,55),seam*.7);h-=seam*.1
    elif kind=='asphalt':
        blend((117,113,103),np.clip((e-.63)*3,0,1)*.65);h+=.12*e
        cracks=np.clip((.012-np.abs(b-.48))*100,0,1)*np.clip((a-.43)*3,0,1);blend((31,33,33),cracks);h-=cracks*.12
        blend((31,37,37),np.clip((a*.7+b*.3-.62)*2.5,0,.5))
    elif kind=='metal':
        rust=np.clip((a*.45+b*.35+c*.2-.52)*7,0,1);blend((106,66,39),rust);h+=rust*.08
    elif kind=='linen':
        weave=np.sin(X*size*np.pi/2)*np.sin(Y*size*np.pi/2);color+=weave[:,:,None]*3;h+=weave*.008
        blend((91,79,56),np.clip((a*.65+b*.35-.60)*2,0,.45))
    Image.fromarray(np.uint8(np.clip(color,0,255))).save(P/f'tex_asylum_{name}.png',compress_level=4)
    dx=(np.roll(h,-1,1)-np.roll(h,1,1))*5;dy=(np.roll(h,-1,0)-np.roll(h,1,0))*5
    normal=np.stack([-dx,-dy,np.ones_like(h)],axis=-1);normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
    Image.fromarray(np.uint8(np.clip(normal*.5+.5,0,1)*255)).save(P/f'tex_asylum_{name}_normal.png',compress_level=4)

def signage(name,title,sub):
    im=Image.new('RGB',(512,256),(56,62,54));d=ImageDraw.Draw(im);d.rounded_rectangle((7,7,505,249),radius=12,outline=(166,164,132),width=5)
    def font(sz):
        for p in ['/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf','C:/Windows/Fonts/arialbd.ttf']:
            if Path(p).exists():return ImageFont.truetype(p,sz)
        return ImageFont.load_default()
    d.text((256,87),title,font=font(43),fill=(228,222,193),anchor='mm');d.text((256,165),sub,font=font(29),fill=(194,188,155),anchor='mm')
    r=np.random.default_rng(sum(map(ord,name)));a=np.asarray(im).astype(np.int16);a+=r.integers(-7,8,(256,512,1),dtype=np.int16);Image.fromarray(np.uint8(np.clip(a,0,255))).save(P/f'tex_asylum_{name}.png')

def generate():
    for i,(name,base,kind,size) in enumerate([
        ('brick',(119,73,55),'brick',1024),('wardwall',(185,180,158),'paint',1024),('basement_wall',(114,119,110),'concrete',1024),('ruin_wall',(153,145,128),'ruin',1024),('plaster',(167,160,145),'paint',1024),('floor_tile',(138,138,121),'tile',1024),('medical_tile',(170,177,163),'tile',1024),('basement_floor',(99,102,94),'concrete',1024),('ward_floor',(123,135,118),'lino',1024),('upper_floor',(116,107,94),'lino',1024),('asphalt',(66,67,65),'asphalt',1024),('linen',(159,151,131),'linen',512),('lamp_off',(84,84,75),'metal',512)]):
        material(name,1800+i,base,kind,size)
    for name,title,sub in [('level_b','B1','TECHNICAL SERVICES'),('level_g','G','RECEPTION'),('level_1','1','PATIENT WARDS'),('level_2','2','RADIO / ARCHIVE'),('level_3','3','CLOSED WARD'),('radio_sign','RADIO','BROADCAST ROOM')]:signage(name,title,sub)
if __name__=='__main__':generate()
