import pathlib,random,math,shutil,zipfile
from asylum_props_v012 import furnish
from exterior_v014 import decorate
from detail_v019 import textures, decorate as detail
# Preserve shipped 0.1.3 textures.
import sys
if "--keep-textures" not in sys.argv:textures()
p=pathlib.Path(__file__).resolve().parents[1]; a=p/'assets/asylum_v04'; a.mkdir(exist_ok=True)

r=random.Random(42); boxes=[]; cols=[]
def box(x,y,z,w,h,d,m='brick',c=True):
 boxes.append((x,y,z,w,h,d,m));
 if c: cols.append((x,y,z,w/2,h/2,d/2))
def wall(x,z,length,y,axis,openings,mat='brick'):
 # openings (center along wall, width, bottom, top)
 start=-length/2
 def piece(lo,hi,b,t):
  if hi-lo>0.001 and t-b>0.001:
   mid=(lo+hi)/2; box(x+mid if axis=='x' else x,y+(b+t)/2,z+mid if axis=='z' else z,hi-lo if axis=='x' else .32,t-b,.32 if axis=='x' else hi-lo,mat)
 for o,w,b,t in sorted(openings):
  lo=o-w/2; hi=o+w/2; piece(start,lo,0,4);piece(lo,hi,0,b);piece(lo,hi,t,4);start=hi
 piece(start,length/2,0,4)
# Asylum V0.5: 4 lateral room blocks, 4 rows, broad corridor grid.
import json
from PIL import Image,ImageDraw,ImageFilter,ImageFont
import numpy as np
rooms=[]; lights=[]; rotations={}; cylinders=[]; glass_triangles=[]
def angled(x,y,z,w,h,d,m,angle):
 box(x,y,z,w,h,d,m,False);rotations[len(boxes)-1]=angle
def cylinder(a,b,ra,rb,m,steps=8):cylinders.append((a,b,ra,rb,m,steps))
# Reproducible texture detail; old materials remain available.
td=a/'textures'; td.mkdir(exist_ok=True)
def surface(name,base,seed,kind,size=512):
 if (td/f'tex_asylum_{name}.png').exists():return
 rng=np.random.default_rng(seed); gen=random.Random(seed)
 low=Image.fromarray(rng.integers(0,256,(32,32),dtype=np.uint8)).resize((size,size),Image.Resampling.BICUBIC)
 noise=(np.asarray(low,dtype=np.float32)-128)*.32+rng.normal(0,4,(size,size))
 arr=np.clip(np.array(base)[None,None,:]+noise[:,:,None],0,255).astype('uint8'); im=Image.fromarray(arr); d=ImageDraw.Draw(im)
 if kind=='tile':
  for x in range(0,size,128):d.line((x,0,x,size),fill=(43,45,43),width=4);d.line((x+4,0,x+4,size),fill=(135,137,125),width=1)
  for y in range(0,size,128):d.line((0,y,size,y),fill=(43,45,43),width=4)
 elif kind=='ceiling':
  for x in range(0,size,256):d.line((x,0,x,size),fill=(70,70,65),width=3)
  for y in range(0,size,256):d.line((0,y,size,y),fill=(70,70,65),width=3)
 elif kind=='door':
  for x in range(0,size,64):d.line((x,0,x,size),fill=(54,41,31),width=2)
 elif kind=='wall':
  for _ in range(30):
   x=gen.randrange(size); y=gen.randrange(size); length=gen.randrange(20,180); pts=[(x,y)]
   for k in range(7):pts.append((pts[-1][0]+gen.randint(-9,9),pts[-1][1]+length//7))
   d.line(pts,fill=(70,66,59),width=gen.randint(1,3))
 # Weathering patches, muted and non-graphic.
 overlay=Image.new('RGBA',(size,size)); od=ImageDraw.Draw(overlay)
 for _ in range(70):
  x=gen.randrange(size);y=gen.randrange(size);rad=gen.randrange(8,55);od.ellipse((x-rad,y-rad,x+rad,y+rad),fill=(36,40,31,gen.randrange(8,32)))
 im=Image.alpha_composite(im.convert('RGBA'),overlay.filter(ImageFilter.GaussianBlur(9))).convert('RGB');im.save(td/f'tex_asylum_{name}.png')
surface('floor_tile',(121,126,116),12,'tile');surface('ceiling',(139,136,124),14,'ceiling');surface('door',(107,81,57),15,'door');surface('wardwall',(122,133,122),16,'wall');surface('linen',(139,138,121),17,'fabric');surface('soil',(70,65,48),18,'soil');surface('metal',(80,84,82),19,'metal');surface('medical_tile',(150,154,144),20,'tile');surface('office',(91,77,59),21,'door');surface('sign',(67,64,54),22,'metal')
# Preserve sign and radio textures shipped with the assets.
# room names by storey, varied room counts and non-uniform lengths
names={-1:['Boiler service','Laundry','Electrical','Archive','Workshop','Storage','Ventilation','Maintenance'],0:['Reception office','Administration','Waiting room','Examination','Kitchen','Cafeteria','Security','Records'],1:['Patient ward','Nurse station','Bathroom','Therapy','Linen store','Patient room'],2:['Medical office','Medical archive','Group therapy','Chapel','Staff office','Observation','Storage'],3:['Old office','Closed ward','Archive','Maintenance','Observation','Storage']}
# Three east/west corridors plus two continuous north/south connectors and central hall.
# Clear widths: center X 10m, side X 6m; horizontal central 8m, outer 6m.
xblocks=[(-77.7,-45),(-39,-5),(5,39),(45,77.7)]
zrows=[(-37.7,-23,-23),(-17,-4,-17),(4,17,17),(23,37.7,23)]
for level in range(-1,4):
 y=level*4
 slabs=[(0,0,156,76)] if level==-1 else [(-40.5,0,75,76),(40.5,0,75,76),(0,-15,6,46),(0,27.5,6,21)]
 for x,z,w,d in slabs:
  box(x,y-.15,z,w,.3,d,'concrete')
  box(x,y+.005,z,w,.01,d,{-1:'basement_floor',0:'wet_tile',1:'ward_floor',2:'ward_floor',3:'upper_floor'}[level],False)
  # underside visible from below; does not add collision
  if level>-1:box(x,y-.306,z,w,.012,d,'ceiling',False)
 # perimeter with proper window and entrance holes
 for z in [-38,38]:
  ops=[]
  for x in range(-72,73,6):
   if level==0 and z==-38 and x==0:ops.append((0,4.4,0,3.3));continue
   if level==-1:continue
   ops.append((x,2.1,1,3.15));box(x,y+.91,z,2.5,.18,.65,'concrete',False);box(x,y+3.26,z,2.5,.22,.55,'concrete',False)
   for dx in [-1,1]:box(x+dx,y+2.06,z,.13,2.1,.19,'wood',False)
   if r.random()<.58:
    for k in range(r.choice([2,3])):angled(x+r.uniform(-.12,.12),y+1.23+k*.67+r.uniform(-.1,.1),z+(-.24 if z<0 else .24),2.3,.24,.13,'wood',r.uniform(-.13,.13))
   else:
    box(x,y+3.04,z,2.05,.14,.15,'rust',False);box(x,y+1.09,z,2.05,.14,.15,'rust',False)
  wall(0,z,156,y,'x',ops)
 for x in [-78,78]:wall(x,0,76,y,'z',[])
 # rooms: front edges have actual door openings; cross corridors remain open.
 for row,(za,zb,front) in enumerate(zrows):
  for block,(xa,xb) in enumerate(xblocks):
   # 24 rooms per storey, with varied lengths: outer rows split 2, inner rows split 1.
   split=xa+(xb-xa)*r.uniform(.40,.60)
   edges=[xa,split,xb] if row in (0,3) else [xa,xb]
   for idx,(left,right) in enumerate(zip(edges,edges[1:])):
    cx=(left+right)/2;cz=(za+zb)/2;length=right-left;depth=zb-za
    name=names[level][len([q for q in rooms if q['level']==level])%len(names[level])]
    if level==2 and row==1 and block==2:name='Radio room';box(cx,y+2.83,front-.18,1.9,.45,.04,'radio',False)
    # four room sides; no double walls on shared partition.
    mat='medical_tile' if name in ('Bathroom','Laundry','Examination') else ('basement_wall' if level==-1 else 'ruin_wall' if level==3 else 'wardwall')
    wall(cx,front,length,y,'x',[(0,1.8,0,2.45)],mat)
    back=zb if front==za else za
    if abs(back)<37:wall(cx,back,length,y,'x',[],mat)
    wall(left,cz,depth,y,'z',[],mat)
    if idx==len(edges)-2:wall(right,cz,depth,y,'z',[],mat)
    # door jambs/lintel + open door leaf beside opening (not blocking route).
    for dx in [-1,1]:box(cx+dx*.94,y+1.2,front,.12,2.4,.4,'wood',False)
    box(cx,y+2.46,front,2.0,.13,.4,'wood',False)
    box(cx+1.12,y+1.15,front+(.85 if front==za else -.85),.10,2.3,1.05,'door',False)
    # furniture away from central access path
    fx=left+2;fz=cz+1.8
    if any(w in name for w in ('ward','Patient','Observation')):
     for off in [0,3.5]:
      box(fx+off,y+.46,fz,2,.22,.95,'metal');box(fx+off,y+.65,fz,1.95,.16,.9,'linen',False);box(fx+off-.72,y+.78,fz,.4,.14,.75,'linen',False)
      for end in [-.91,.91]:
       for dz in [-.40,.40]:cylinder((fx+off+end,y+.20,fz+dz),(fx+off+end,y+1.02,fz+dz),.028,.028,'metal',6)
       cylinder((fx+off+end,y+1.02,fz-.40),(fx+off+end,y+1.02,fz+.40),.028,.028,'metal',6)
      for dx in [-.8,.8]:
       for dz in [-.32,.32]:box(fx+off+dx,y+.18,fz+dz,.10,.36,.10,'rust',False)
    elif name in ('Radio room','Security','Staff office','Administration','Reception office','Old office','Records','Medical archive','Archive'):
     box(fx,y+.8,fz,2.6,.15,1,'office');box(fx-1.1,y+.36,fz,.14,.72,.85,'metal',False);box(fx+1.1,y+.36,fz,.14,.72,.85,'metal',False)
     if name in ('Radio room','Security'):
      for j in range(3):box(fx-0.8+j*.8,y+1.12,fz,.65,.45,.4,'metal',False);box(fx-.8+j*.8,y+1.15,fz-.22,.45,.24,.025,'glass',False)
    else:
     box(fx,y+1.0,fz,1.1,2.0,.7,'metal')
     for j in range(3):box(fx,y+.45+j*.5,fz-.37,1,.05,.05,'rust',False)
    furnish(box,cylinder,name,left,right,za,zb,y,front)
    box(cx,y+3.70,cz,1.1,.14,.35,'lamp' if len(rooms)%3==0 else 'lamp_off',False)
    if (len(rooms)%3)==0:lights.append((cx,y+3.45,cz,8,1.0))
    rooms.append(dict(level=level,name=name,x=cx,z=cz,door_x=cx,door_z=front,approach_z=front+(-1.5 if front==za else 1.5),inside_z=front+(2.0 if front==za else -2.0)))
 # Corridor pipes, wall lights and PA boxes above head height.
 for z in [-22,22]:
  for xa,xb in xblocks:
   cylinder((xa,y+3.45,z),(xb,y+3.45,z),.075,.075,'rust',6)
 for x in [-42,42]:
  for z in [-12,12]:
   box(x+2.55,y+3.08,z,.4,.4,.35,'metal',False)
   box(x+2.30,y+3.08,z,.12,.28,.26,'rust',False)
 # Main reception desk in central lobby, away from center path.
 if level==0:
  box(3.4,y+.60,-31,2.1,1.2,3.8,'office');box(3.4,y+1.23,-31,2.3,.12,4,'wood',False)
  for z in [-35,-27]:box(-3.4,y+.45,z,1.1,.25,2.4,'metal');box(-3.8,y+.88,z,.14,.65,2.4,'wood',False)
 # corridor fixtures; center path clear for player
 for z in [-20,0,20]:
  for x in range(-70,71,14):
   on=(int((x+70)/14)+int((z+20)/20)+level)%5!=0
   box(x,y+3.72,z,1.5,.13,.36,'lamp' if on else 'lamp_off',False)
   if on:lights.append((x,y+3.45,z,10,1.4))
   if x%28==0:box(x,y+3.3,z+1.8,.35,.28,.25,'metal',False)
 for x in [-42,42]:
  for z in [-30,-10,10,30]:box(x,y+3.72,z,.36,.13,1.3,'lamp',False);lights.append((x,y+3.45,z,9,1.2))
 if level>=0:
  for z in [-38.2,38.2]:box(0,y+.15,z,156,.25,.5,'concrete',False)
# keep validated stair footprint unchanged
# U-shaped stair flights, both runs have 4m vertical spacing to the next level.
# Shaft x=-3..3, z=8..17. Lower run on left, upper on right.
for level in range(-1,3):
 y=level*4
 for i in range(10):
  box(-1.5,y+(i+1)*.2-.1,8.325+i*.65,2.8,.2,.65,'concrete')
  box(1.5,y+2+(i+1)*.2-.1,14.175-i*.65,2.8,.2,.65,'concrete')
 box(0,y+1.85,15.75,6,.3,2.5,'concrete')
 # outer walls prevent walking into the shaft from the sides/rear
 for x in [-3.1,3.1]:box(x,y+2,12.5,.2,4,9,'plaster')
 box(0,y+2,17.1,6.4,4,.2,'plaster')
 # separator prevents crossing between flights at unequal heights
 box(0,y+2,11.25,.16,4,6.5,'plaster')
# top floor safety barrier (only right run exits onto this floor)
box(-1.5,12.5,8,2.8,1,.15,'rust')
# roof + decorative facades
box(0,16.15,0,157,.3,77,'concrete');box(0,15.994,0,156,.012,76,'ceiling',False)
for z in [-38,38]:box(0,16.8,z,157,1.3,.4,'brick')
for x in [-78,78]:box(x,16.8,0,.4,1.3,76,'brick')
for x in [-75,-45,-39,-9,9,39,45,75]:
 box(x,8,-38.35,.65,16,.55,'concrete',False);box(x,8,38.35,.65,16,.55,'concrete',False)
for x in [-7,-3,3,7]:box(x,2.8,-39.2,.65,5.6,.8,'concrete')
for x in [-5,0,5]:
 for i in range(19):
  t=math.pi*i/18;angled(x+2*math.cos(t),3.35+2*math.sin(t),-39.2,.40,.42,.8,'concrete',t)
box(0,6.1,-39.0,16,.32,.6,'concrete',False);box(0,6.65,-39.05,13,1.3,.16,'sign',False)
box(0,17.5,-35,18,3,7,'brick');box(0,19.2,-35,19,.4,8,'concrete')
# ground split to avoid filling basement; paths and weathered courtyard
for x,z,w,d in [(-139,0,122,400),(139,0,122,400),(0,-119,156,162),(0,119,156,162)]:box(x,-.3,z,w,.6,d,'soil')
box(0,.01,-119,8,.02,162,'asphalt',False);box(-49,.012,-78,54,.024,47,'asphalt',False)
for i in range(12):box(-73+i*4,.028,-78,.12,.02,5,'concrete',False)
for x in range(-184,185,8):
 if abs(x)>12:box(x,1.2,-145,.18,2.4,.18,'rust');box(x+3.7,1.7,-145,7.4,.12,.12,'rust',False);box(x+3.7,.6,-145,7.4,.12,.12,'rust',False)
for x in [-12,12]:box(x,2,-145,1.6,4,1.6,'concrete')
for i in range(65):
 x=r.uniform(-180,180);z=r.uniform(-140,180)
 if abs(x)<82 and abs(z)<45 or abs(x)<8:continue
 box(x,.15,z,r.uniform(.3,1.4),.3,r.uniform(.3,1.4),'concrete',False)
# Low-poly trees with tapered cylindrical trunks and irregular branching.
for i in range(32):
 x=r.uniform(-178,178);z=r.uniform(-136,170)
 if (abs(x)<83 and abs(z)<44) or abs(x)<12 or (-80<x<-17 and -105<z<-52):continue
 h=r.uniform(5,9);top=(x+r.uniform(-.7,.7),h,z+r.uniform(-.7,.7));cylinder((x,0,z),top,.23,.06,'wood',7)
 box(x,1.4,z,.40,2.8,.40,'wood')
 for j in range(3):
  height=h*(.42+.17*j);a0=(x,height,z);ang=r.uniform(0,math.tau);length=r.uniform(1.6,3.0);b0=(x+math.cos(ang)*length,height+r.uniform(1.2,2.5),z+math.sin(ang)*length)
  cylinder(a0,b0,.09,.025,'wood',6)
  cylinder(b0,(b0[0]+math.cos(ang+.7),b0[1]+1,b0[2]+math.sin(ang+.7)),.025,.008,'wood',5)
# Two recognizable abandoned wheelchairs and a gurney in the lobby/courtyard.
for x,z in [(-9,-42),(11,-47)]:
 box(x,.49,z,.55,.09,.55,'metal');box(x,.84,z+.23,.55,.62,.08,'linen',False)
 for side in [-1,1]:
  xx=x+side*.36;cylinder((xx-.045,.36,z),(xx+.045,.36,z),.36,.36,'rust',16)
  cylinder((xx-.05,.14,z-.38),(xx+.05,.14,z-.38),.13,.13,'metal',10)
  box(xx,.59,z,.06,.36,.55,'rust',False)
# independent service outbuildings with doors, hollow interiors
for x,z,w,d in [(105,50,24,16),(-110,45,18,14)]:
 box(x,.05,z,w,.1,d,'concrete');wall(x,z-d/2,w,0,'x',[(0,2.4,0,2.7)]);wall(x,z+d/2,w,0,'x',[]);wall(x-w/2,z,d,0,'z',[]);wall(x+w/2,z,d,0,'z',[]);box(x,4.15,z,w+.6,.3,d+.6,'concrete')
# Non-colliding, wall-mounted wayfinding signs and door hardware.
for level in range(-1,4):
 y=level*4
 label={-1:'level_b',0:'level_g',1:'level_1',2:'level_2',3:'level_3'}[level]
 for q in sorted((q for q in rooms if q['level']==level),key=lambda q:abs(q['x'])+abs(q['door_z']))[:2]:
  side=1 if q['approach_z']>q['door_z'] else -1
  box(q['x'],y+2.92,q['door_z']+side*.19,1.30,.65,.045,label,False)
for q in rooms:
 y=q['level']*4; x=q['door_x'];z=q['door_z'];side=1 if q['approach_z']>z else -1
 # handle on existing open door, close to the leaf and out of the doorway
 box(x+1.04,y+1.05,z-side*1.12,.08,.07,.22,'rust',False)
 if q['name']=='Radio room':box(x,y+2.98,z+side*.22,1.60,.70,.05,'radio_sign',False)
decorate(box,angled,cylinder,lights)
detail(box,angled,cylinder,rooms,lights)
# Ragged, opaque reflective remnants of window panes (no collider changes).
wr=random.Random(1919)
for side in (-1,1):
 for level in range(4):
  for x in range(-72,73,6):
   if side==-1 and level==0 and x==0:continue
   if wr.random()<.30:continue
   y=level*4;z=side*38.03
   for direction in (-1,1):
    xx=x+direction*1.01
    for k in range(3):
     lo=y+1.05+k*.68; hi=lo+.65
     reach=wr.uniform(.15,.55)
     glass_triangles.append(([(xx,lo,z),(xx-direction*reach,lo+wr.uniform(.1,.45),z),(xx,hi,z)],side))

# Room metadata and light data are generated together with visual and collision geometry.
(a/'layout_v05.json').write_text(json.dumps({'room_count':len(rooms),'rooms':rooms},indent=2),encoding='utf-8')
with (p/'src/AsylumLights.h').open('w') as f:
 f.write('#pragma once\nstruct AsylumLight { float x,y,z,radius,power; };\ninline constexpr AsylumLight kAsylumLights[] = {\n')
 for q in lights:f.write('{'+','.join(f'{v:.3f}f' for v in q)+'},\n')
 f.write('};\n')
with (p/'src/AsylumRooms.h').open('w') as f:
 f.write('#pragma once\nstruct AsylumRoom { float y,x,door,approach,inside; };\ninline constexpr AsylumRoom kAsylumRooms[] = {\n')
 for q in rooms:f.write('{'+','.join(f'{v:.4f}f' for v in (q['level']*4,q['door_x'],q['door_z'],q['approach_z'],q['inside_z']))+'},\n')
 f.write('};\n')
print('Rooms:',len(rooms),'lights:',len(lights))
# write OBJ in RH coordinates; importer flips Z
materials=sorted({b[-1] for b in boxes}|{c[4] for c in cylinders}|{'facade_ruin','window_shard'}); obj=a/'asylum_v04_world.obj'; mtl=a/'asylum_v04_world.mtl'
with mtl.open('w') as f:
 for m in materials:f.write(f'newmtl {m}\nKd 0.9 0.9 0.9\nd 1\nmap_Kd textures/tex_asylum_{m}.png\n')
with obj.open('w') as f:
 f.write('mtllib asylum_v04_world.mtl\n'); n=0;uv=0;nn=0
 for bi,(x,y,z,w,h,d,m) in enumerate(boxes):
  v=[(x+sx*w/2,y+sy*h/2,-(z+sz*d/2)) for sx,sy,sz in [(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]]
  ang=rotations.get(bi,0);ca,sa=math.cos(ang),math.sin(ang)
  if ang:v=[(x+(vx-x)*ca-(vy-y)*sa,y+(vx-x)*sa+(vy-y)*ca,vz) for vx,vy,vz in v]
  for q in v:f.write('v %.4f %.4f %.4f\n'%q)
  f.write('usemtl '+m+'\n')
  for ids,normal,uw,vh in [([0,1,2,3],(0,0,1),w,h),([7,6,5,4],(0,0,-1),w,h),([0,3,7,4],(-1,0,0),d,h),([1,5,6,2],(1,0,0),d,h),([3,2,6,7],(0,1,0),w,d),([0,4,5,1],(0,-1,0),w,d)]:
   exterior=(m=='brick' and y>=0 and ((abs(z)==38 and d==.32 and ((z<0 and ids==[0,1,2,3]) or (z>0 and ids==[7,6,5,4]))) or (abs(x)==78 and w==.32 and ((x<0 and ids==[0,3,7,4]) or (x>0 and ids==[1,5,6,2])))))
   f.write('usemtl '+('facade_ruin' if exterior else m)+'\n')
   tile=1.0 if exterior or m in ('tile','floor_tile','medical_tile','ceiling','wood','door','brick','ward_floor','upper_floor','wet_tile') else 2.5
   nx,ny,nz=normal;nn+=1;f.write('vn %.6f %.6f %.6f\n'%(nx*ca-ny*sa,nx*sa+ny*ca,nz))
   uvs=[(0,0),(1,0),(1,1),(0,1)] if m in ('sign','radio','level_b','level_g','level_1','level_2','level_3','radio_sign','hospital_sign','pa_sign') else ([(0,0),(0,vh/tile),(uw/tile,vh/tile),(uw/tile,0)] if ids in ([0,3,7,4],[0,4,5,1]) else [(0,0),(uw/tile,0),(uw/tile,vh/tile),(0,vh/tile)])
   if m in ('level_b','level_g','level_1','level_2','level_3','radio_sign','hospital_sign','pa_sign') and ids==[7,6,5,4]:uvs=[(1,1),(0,1),(0,0),(1,0)]
   for u,t in uvs:f.write(f'vt {u:.4f} {t:.4f}\n')
   f.write('f '+' '.join(f'{n+j+1}/{uv+k+1}/{nn}' for k,j in enumerate(ids))+'\n');uv+=4
  n+=8
 # Round low-poly props and tapered branches. Export each face with a valid normal and UVs.
 for aa,bb,ra,rb,m,steps in cylinders:
  aa=np.array(aa,dtype=float)*[1,1,-1];bb=np.array(bb,dtype=float)*[1,1,-1];axis=bb-aa;axis/=np.linalg.norm(axis)
  ref=np.array([0,1,0]) if abs(axis[1])<.9 else np.array([1,0,0]);u=np.cross(axis,ref);u/=np.linalg.norm(u);v0=np.cross(axis,u)
  ring=[[(center+rad*(u*math.cos(i*math.tau/steps)+v0*math.sin(i*math.tau/steps))) for i in range(steps)] for center,rad in [(aa,ra),(bb,rb)]]
  f.write('usemtl '+m+'\n')
  faces=[[ring[0][i],ring[0][(i+1)%steps],ring[1][(i+1)%steps],ring[1][i]] for i in range(steps)]
  faces += [[aa,ring[0][(i+1)%steps],ring[0][i]] for i in range(steps)] + [[bb,ring[1][i],ring[1][(i+1)%steps]] for i in range(steps)]
  for face in faces:
   norm=np.cross(face[1]-face[0],face[2]-face[0]);norm/=np.linalg.norm(norm);nn+=1;f.write('vn %.6f %.6f %.6f\n'%tuple(norm))
   for q in face:f.write('v %.4f %.4f %.4f\n'%tuple(q))
   for t in [(0,0),(1,0),(1,1),(0,1)][:len(face)]:f.write('vt %.4f %.4f\n'%t)
   f.write('f '+' '.join(f'{n+j+1}/{uv+j+1}/{nn}' for j in range(len(face)))+'\n');n+=len(face);uv+=len(face)
 # Separate reflective opaque glass fragments inside window frames.
 f.write('usemtl window_shard\n')
 for face,side in glass_triangles:
  nn+=1;f.write('vn 0 0 %d\n'%(-side))
  for vx,vy,vz in face:f.write('v %.4f %.4f %.4f\n'%(vx,vy,-vz))
  for u,v in [(0,0),(.5,.4),(0,1)]:f.write('vt %.4f %.4f\n'%(u,v))
  f.write('f '+' '.join(f'{n+j+1}/{uv+j+1}/{nn}' for j in range(3))+'\n');n+=3;uv+=3
with (p/'src/AsylumCollision.h').open('w') as f:
 f.write('#pragma once\n#include "physics/PhysicsWorld.h"\ninline void LoadAsylumCollision(eage::physics::IPhysicsWorld& w){\n')
 for b in cols:f.write('w.AddStaticBox({%.5ff,%.5ff,%.5ff},{%.5ff,%.5ff,%.5ff});\n'%b)
 f.write('}\n')
print(len(boxes),len(cols),len(boxes)*12+sum(c[-1]*4 for c in cylinders)+len(glass_triangles))
