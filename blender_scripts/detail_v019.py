"""Deterministic, non-blocking visual details for the existing asylum layout."""
import math, random
from graphics_v013 import material, signage

def textures():
    for i,(name,base,kind,size) in enumerate([
        ('facade_ruin',(155,146,130),'ruin',2048),('ruin_wall',(153,144,128),'ruin',1024),
        ('wet_tile',(121,119,108),'tile',1024),('wet_paving',(69,70,65),'asphalt',1024),
        ('pipe_old',(82,77,64),'metal',512),('paper_old',(155,149,123),'linen',256),
        ('debris',(115,105,86),'concrete',512),('bark_old',(69,60,48),'concrete',512),('window_shard',(49,65,68),'metal',256)]):
        material(name,1900+i,base,kind,size)
    signage('hospital_sign','TRANS-ALLEGHENY','STATE HOSPITAL')
    signage('pa_sign','RADIO','RADIOWEZEL')

def decorate(box,angled,cylinder,rooms,lights):
    r=random.Random(1904)
    def b(x,y,z,w,h,d,m):box(x,y,z,w,h,d,m,False)
    # Low-profile surface details: no new colliders or blocked doorways.
    for level in range(-1,4):
        y=level*4
        for z in (-20,0,20):
            for x0,x1 in ((-77,-45),(-39,-5),(5,39),(45,77)):
                for side in (-1,1):
                    zz=z+side*2.35
                    for off in (0,.23):
                        cylinder((x0,y+3.46-off,zz),(x1,y+3.46-off,zz),.064,.064,'pipe_old',8)
                    for x in range(int(x0)+2,int(x1),5):
                        b(x,y+3.67,zz,.07,.35,.08,'rust')
                        cylinder((x-.055,y+3.46,zz),(x+.055,y+3.46,zz),.09,.09,'rust',8)
                        # Floor debris is strictly away from central walking lane.
                        if r.random()<.75:
                            for k in range(3):
                                b(x+r.uniform(-.6,.6),y+.025,z+side*r.uniform(2.0,2.6),r.uniform(.06,.24),r.uniform(.015,.05),r.uniform(.07,.22),'debris')
                        if r.random()<.45:b(x,y+.017,z+side*1.95,.29,.012,.21,'paper_old')
            for x in range(-70,71,14):
                # Metal fixture housing around existing lamp.
                b(x,y+3.84,z,1.64,.12,.43,'pipe_old')
                for dz in (-.22,.22):b(x,y+3.72,z+dz,1.62,.08,.04,'rust')
                for dx in (-.77,.77):b(x+dx,y+3.70,z,.05,.13,.43,'metal')
        # Radiators and speaker grilles along wall, away from door openings.
        for q in (q for q in rooms if q['level']==level):
            x=q['door_x']-2.1; z=q['door_z']; side=1 if q['approach_z']>z else -1
            zz=z+side*.24
            for i in range(6):
                cylinder((x+i*.105,y+.27,zz),(x+i*.105,y+.83,zz),.042,.042,'pipe_old',8)
            for yy in (.27,.83):cylinder((x-.04,y+yy,zz),(x+.58,y+yy,zz),.047,.047,'rust',8)
            if r.random()<.25:
                b(x,y+2.99,z+side*.24,.44,.38,.16,'metal')
                for i in range(6):b(x,y+2.85+i*.05,z+side*.33,.32,.017,.025,'window_dark')
                b(x,y+2.72,z+side*.33,.4,.13,.025,'pa_sign')
    # Hospital name at front, facing approach; roof and awning detail.
    b(0,6.65,-39.16,12.9,1.24,.11,'hospital_sign')
    for x in range(-7,8,2):
        b(x,5.75,-40.3,.10,.17,3.8,'rust')
        cylinder((x,5.63,-41.8),(x,6.0,-38.7),.045,.045,'rust',8)
    for x in (-7,7):
        for z in (-41.9,-39.4):
            cylinder((x,0.06,z),(x,5.77,z),.075,.075,'rust',8)
    # Roof service pipes and silhouettes.
    for x in (-58,-28,28,58):
        b(x,17.05,25,2.2,1.5,2.6,'facade_stone')
        b(x,17.85,25,2.5,.12,2.9,'rust')
        cylinder((x,17.9,25),(x,19.5,25),.22,.22,'pipe_old',10)
    # Bare trees near front (visual only, outside entrance route).
    for x,z in [(-18,-53),(23,-56),(-64,-56),(65,-56)]:
        h=r.uniform(6,9); top=(x+.3,h,z-.25)
        cylinder((x,0,z),top,.23,.065,'bark_old',9)
        for i in range(7):
            t=.35+i*.078; start=(x+.3*t,h*t,z-.25*t); ang=r.uniform(0,math.tau); length=r.uniform(1.7,3.4)
            end=(start[0]+math.cos(ang)*length,start[1]+r.uniform(1,2.5),start[2]+math.sin(ang)*length)
            cylinder(start,end,.085,.023,'bark_old',7)
            for j in (-1,1):
                a=ang+j*.65; e=(end[0]+math.cos(a)*1.1,end[1]+.9,end[2]+math.sin(a)*1.1)
                cylinder(end,e,.025,.004,'bark_old',5)
    # Weathered pavement, damp patches and narrow curbs beside clear access.
    for side in (-1,1):
        for i in range(50):
            x=side*r.uniform(5,72); z=r.uniform(-49,-42.8)
            b(x,.045,z,r.uniform(.22,1.2),.012,r.uniform(.15,.55),'wet_paving')
        for i in range(30):
            x=side*r.uniform(8,76);z=r.uniform(-49,-46)
            b(x,.042,z,r.uniform(.12,.45),.035,r.uniform(.10,.30),'debris')
