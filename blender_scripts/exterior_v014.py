"""Exterior-only additions; retain existing colliders and interiors."""
import math, random
from graphics_v013 import material

def textures():
    material('facade_ruin',4014,(158,150,131),'ruin',1024)
    material('facade_stone',4015,(126,123,111),'concrete',512)
    material('wet_paving',4016,(57,61,60),'asphalt',512)
    material('window_dark',4017,(29,37,40),'metal',256)
    material('dry_grass',4018,(91,85,49),'linen',256)

def decorate(box,angled,cylinder,lights):
    rng=random.Random(1414)
    def b(x,y,z,w,h,d,m):box(x,y,z,w,h,d,m,False)
    for side in (-1,1):
        z=side*38.38
        for floor in range(4):
            y=floor*4
            for x in range(-72,73,6):
                if side==-1 and floor==0 and x==0:continue
                for dx in (-1.13,1.13):b(x+dx,y+2.07,z,.20,2.52,.25,'facade_stone')
                b(x,y+3.33,z,2.66,.25,.34,'facade_stone')
                b(x,y+.91,z,2.70,.20,.38,'facade_stone')
                for dx in (-.68,0,.68):
                    if rng.random()<.78:b(x+dx,y+2.08,side*38.22,.045,2.05,.065,'rust')
                if rng.random()<.65:b(x,y+2.20,side*38.22,2.05,.055,.06,'rust')
                if rng.random()<.33:angled(x,y+1.50,z+side*.12,2.35,.20,.10,'wood',rng.uniform(-.24,.24))
            b(0,y+3.82,side*38.34,156,.22,.46,'facade_stone')
        b(0,17.48,side*38.10,157.5,.20,.80,'facade_stone')
        if side==1:b(0,.35,side*38.25,156,.55,.18,'facade_stone')
        else:
            for x in (-40,40):b(x,.35,z,75,.55,.18,'facade_stone')
        for x in (-76,-40,40,76):cylinder((x,.25,side*38.62),(x,16.75,side*38.62),.075,.075,'rust',8)
    # Solid end walls: decorative recessed window panels, not holes.
    for side in (-1,1):
        x=side*78.24
        for floor in range(4):
            y=floor*4
            b(x,y+3.83,0,.35,.21,76,'facade_stone')
            for z in range(-30,31,10):
                b(x,y+2.05,z,.12,2.05,1.72,'window_dark')
                for dz in (-.96,.96):b(x+side*.09,y+2.05,z+dz,.22,2.40,.17,'facade_stone')
                for dy in (-1.12,1.12):b(x+side*.09,y+2.05+dy,z,.24,.18,2.1,'facade_stone')
                for dz in (-.50,0,.50):b(x+side*.12,y+2.05,z+dz,.06,2.05,.055,'rust')
        b(side*78.1,17.48,0,.80,.20,76,'facade_stone')
    # Portico preserves existing 4.4m opening and flat approach.
    b(0,5.96,-40.3,15.8,.22,3.8,'facade_stone')
    b(0,6.17,-40.3,16.3,.14,4.1,'facade_stone')
    for x in (-7,-3,3,7):
        b(x,.28,-39.2,.92,.50,1.04,'facade_stone')
        b(x,3.08,-39.2,.90,.24,1.04,'facade_stone')
    for x in (-2.85,2.85):
        b(x,2.75,-38.62,.24,.30,.18,'rust')
        b(x,2.63,-38.79,.25,.14,.27,'lamp')
        lights.append((x,2.65,-39.0,12,1.6))
    b(0,.028,-43.1,15,.035,9.7,'facade_stone')
    for side in (-1,1):
        b(side*42,.021,-40.25,68,.025,3.7,'wet_paving')
        for i in range(30):
            x=side*rng.uniform(8,76);z=rng.uniform(-43.8,-42.2)
            b(x,.048,z,rng.uniform(.15,.80),.016,rng.uniform(.10,.60),'wet_paving')
        for i in range(100):
            x=side*rng.uniform(9,77);z=rng.uniform(-46,-44.3);h=rng.uniform(.13,.5)
            for j in range(3):
                angle=rng.uniform(0,math.tau);length=rng.uniform(.06,.18)
                cylinder((x,.015,z),(x+math.cos(angle)*length,h,z+math.sin(angle)*length),.015,.002,'dry_grass',3)
