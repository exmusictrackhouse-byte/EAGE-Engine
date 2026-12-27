"""Original modular low-poly hospital props, placed away from doorways."""
def furnish(box,cylinder,name,left,right,za,zb,y,front):
    x=right-2.1; z=zb-1.6 if front==za else za+1.6
    def b(dx,dy,dz,w,h,d,m='metal',solid=False):
        box(x+dx,y+dy,z+dz,w,h,d,m,solid)
    def rod(a,c,r=.025,m='metal'):
        cylinder((x+a[0],y+a[1],z+a[2]),(x+c[0],y+c[1],z+c[2]),r,r,m,6)
    def chair(dx=0,dz=-.8):
        b(dx,.46,dz,.46,.075,.46,'wood',True)
        b(dx,.76,dz-.2,.45,.43,.075,'wood')
        for xx in [-.18,.18]:
            for zz in [-.18,.18]:rod((dx+xx,.03,dz+zz),(dx+xx,.43,dz+zz),.024,'rust')
    if name in ('Bathroom','Laundry','Examination'):
        b(0,.78,0,.68,.16,.53,'medical_tile',True);b(0,.87,0,.49,.018,.32,'metal')
        rod((0,.7,0),(0,.22,0),.038);rod((0,.86,.17),(0,1.05,.17));rod((0,1.05,.17),(0,1.05,-.03))
        b(0,1.44,.27,.54,.67,.035,'glass')
        if name=='Laundry':
            b(-1.3,.52,0,.7,1.04,.7,'metal',True);b(-1.3,.56,-.37,.52,.52,.03,'glass')
        elif name=='Bathroom':
            b(-1.3,.23,0,.4,.46,.58,'medical_tile',True);b(-1.3,.48,0,.44,.08,.56,'medical_tile');b(-1.3,.76,.19,.43,.48,.22,'medical_tile')
    elif any(k in name for k in ('ward','Patient','Observation')):
        b(0,.38,0,.55,.76,.55,'metal',True)
        for h in [.26,.57]:b(0,h,-.29,.50,.28,.035,'metal');b(0,h,-.32,.19,.035,.035,'rust')
        chair(-1,0)
    elif name in ('Radio room','Security'):
        b(0,.95,0,1,1.9,.60,'metal',True)
        for i in range(5):
            h=.3+i*.32;b(0,h,-.315,.92,.28,.035,'radio' if i==4 else 'rust')
            for j in range(3):b(-.29+j*.19,h,-.345,.07,.07,.04,'metal')
        chair(-1.1,0)
    elif name in ('Archive','Medical archive','Records','Storage','Linen store','Workshop','Maintenance','Electrical','Ventilation','Boiler service'):
        for dx in [-.68,.68]:
            for dz in [-.24,.24]:rod((dx,.05,dz),(dx,1.85,dz),.035,'rust')
        for h in [.18,.64,1.12,1.65]:b(0,h,0,1.48,.055,.58,'metal',True)
        for dx,h,w in [(-.35,.86,.46),(.34,1.36,.45),(-.39,1.83,.32)]:b(dx,h,0,w,.34,.43,'office')
    elif name in ('Kitchen','Cafeteria','Waiting room','Group therapy','Therapy','Chapel'):
        b(0,.78,0,1.7,.08,.8,'office',True)
        for dx in [-.73,.73]:
            for dz in [-.3,.3]:rod((dx,.04,dz),(dx,.74,dz))
        chair();chair(0,.8)
    else:
        b(0,.95,0,1.15,1.9,.55,'metal',True)
        for dx in [-.29,.29]:
            b(dx,.96,-.295,.54,1.8,.035);b(dx+.13,.98,-.33,.045,.18,.035,'rust')
            for h in [1.50,1.57,1.64]:b(dx,h,-.318,.34,.022,.018,'rust')
        chair(-1.1,0)
