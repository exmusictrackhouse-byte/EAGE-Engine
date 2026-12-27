import pathlib,random,math,shutil,zipfile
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
# rectangular 156 x 76 complex with central corridor, four room wings, stair shaft at center rear
for level in range(-1,4):
 y=level*4
 # slabs split around stairwell x=-3..3,z=8..17
 for x,z,w,d in ([(0,0,156,76)] if level==-1 else [(-40.5,0,75,76),(40.5,0,75,76),(0,-15,6,46),(0,27.5,6,21)]): box(x,y-.15,z,w,.3,d,'concrete')
 # front/rear facades with actual holes
 for z in [-38,38]:
  ops=[]
  for x in range(-72,73,6):
   if level==0 and z==-38 and abs(x)<3: ops.append((x,4,0,3.3));continue
   if level==-1: continue
   ops.append((x,2.1,1,3.15))
   box(x,y+.9,z,2.5,.18,.65,'concrete',False);box(x,y+3.25,z,2.5,.22,.55,'concrete',False)
   if r.random()<.55:
    for k in range(3): box(x+r.uniform(-.15,.15),y+1.25+k*.65,z+(-.24 if z<0 else .24),2.3,.24,.13,'wood',False)
   else:
    for dx in [-1,1]:box(x+dx,y+2.05,z,.12,2.1,.18,'rust',False)
  wall(0,z,156,y,'x',ops)
 for x in [-78,78]:wall(x,0,76,y,'z',[])
 # 24 rooms per level: six per quadrant; corridor at z +/- 19, center cross passage
 for side in [-1,1]:
  for row in [-1,1]:
   zc=row*19
   for i in range(6):
    x=side*(8+i*12)
    # rooms on outer side of corridor, doors facing corridor
    zz=zc+row*3
    wall(x,zz,12,y,'x',[(0,1.8,0,2.4)],'plaster')
    box(x-side*6,y+2, row*30,.25,4,16,'plaster')
    if i==5:box(x+side*6,y+2,row*30,.25,4,16,'plaster')
    box(x+2,y+.45,row*31,2,.9,.85,'rust');box(x+2,y+.96,row*31,2,.15,.85,'tile',False)
    box(x,y+3.75,row*29,1,.15,.4,'lamp',False)
 # trim bands
 if level>=0:
  for z in [-38.2,38.2]:box(0,y+.15,z,156,.25,.5,'concrete',False)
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
# roof
box(0,16.15,0,157,.3,77,'concrete');
for z in [-38,38]:box(0,16.8,z,157,1.3,.4,'brick')
# entrance framing, central tower trim
for x in [-7,-3,3,7]:box(x,3,-39.2,.8,6,.9,'concrete')
for x in [-5,0,5]:
 for i in range(13):
  t=math.pi*i/12;box(x+2*math.cos(t),3.5+2*math.sin(t),-39.2,.52,.52,.8,'concrete',False)
box(0,6.4,-39.1,16,.5,1,'concrete');box(0,17.5,-35,18,3,7,'brick');box(0,19.2,-35,19,.4,8,'concrete')
# ground split to keep basement accessible
for x,z,w,d in [(-139,0,122,400),(139,0,122,400),(0,-119,156,162),(0,119,156,162)]:box(x,-.3,z,w,.6,d,'asphalt')
for i in range(90):
 x=r.uniform(-180,180);z=r.uniform(-180,180)
 if abs(x)<82 and abs(z)<45:continue
 box(x,.15,z,r.uniform(.3,1.4),.3,r.uniform(.3,1.4),'concrete',False)
# write OBJ in RH coordinates; importer flips Z
materials=sorted({b[-1] for b in boxes}); obj=a/'asylum_v04_world.obj'; mtl=a/'asylum_v04_world.mtl'
with mtl.open('w') as f:
 for m in materials:f.write(f'newmtl {m}\nKd 0.9 0.9 0.9\nd 1\nmap_Kd textures/tex_asylum_{m}.png\n')
with obj.open('w') as f:
 f.write('mtllib asylum_v04_world.mtl\n'); n=0;uv=0;nn=0
 for x,y,z,w,h,d,m in boxes:
  v=[(x+sx*w/2,y+sy*h/2,-(z+sz*d/2)) for sx,sy,sz in [(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]]
  for q in v:f.write('v %.4f %.4f %.4f\n'%q)
  f.write('usemtl '+m+'\n')
  for ids,normal,uw,vh in [([0,1,2,3],(0,0,1),w,h),([7,6,5,4],(0,0,-1),w,h),([0,3,7,4],(-1,0,0),d,h),([1,5,6,2],(1,0,0),d,h),([3,2,6,7],(0,1,0),w,d),([0,4,5,1],(0,-1,0),w,d)]:
   nn+=1;f.write('vn %d %d %d\n'%normal)
   for u,t in [(0,0),(uw/2,0),(uw/2,vh/2),(0,vh/2)]:f.write(f'vt {u:.4f} {t:.4f}\n')
   f.write('f '+' '.join(f'{n+j+1}/{uv+k+1}/{nn}' for k,j in enumerate(ids))+'\n');uv+=4
  n+=8
with (p/'src/AsylumCollision.h').open('w') as f:
 f.write('#pragma once\n#include "physics/PhysicsWorld.h"\ninline void LoadAsylumCollision(eage::physics::IPhysicsWorld& w){\n')
 for b in cols:f.write('w.AddStaticBox({%.5ff,%.5ff,%.5ff},{%.5ff,%.5ff,%.5ff});\n'%b)
 f.write('}\n')
print(len(boxes),len(cols),len(boxes)*12)
