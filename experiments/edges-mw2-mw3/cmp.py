import random,sys
from run import *
g=sys.argv[1]
def cases():
    R=random.Random(5); out=[]
    names=['hud_javelin_lock_box','button','gunship_overlay_tow','black','white','hud_javelin_bg','mw2_main_cloud_overlay','background_image','gasmask_overlay','javelin_overlay_grain','fullscreen_dirt_left','cinematic','animbg_blur_back','mw2_main_sp_image',None]
    for style in (0,1,2,3,5):
        for border in(0,1,2,3,4):
            for flag in(0,0x10000,0x10010,0x10020):
                for n in names:
                    rect=R.choice([(-427,-240,854,480),(10,20,64,64),(-80,-40,160,80),(0,0,2000,1),(-426.6665,-240,853.333,480),(0,0,1708,480),(-320,-240,640,480),(5,5,-64,30)])
                    if n is None and style in(3,5): continue
                    out.append((rect,R.choice([(2,2),(0,0),(1,1),(4,4)]),style,n,tuple(R.random() for _ in range(4)),tuple(R.random() for _ in range(4)),border,R.choice([0,1,2.5]),flag,R.choice([1.0,1.0,.8]),R.random()))
    return out
last=[0]; cs=cases(); res=[]
for ed in(False,True):
    G=Game(g,ed); r=[]
    for c in cs:
        last[0]=c; print(c,file=open("last.txt","w")); r.append(list(G.paint(*c)))
    res.append(r); G.free()
same=diff=bad=0
special=('hud_','gasm','whit','mw2_','anim','back')
for c,a,b in zip(cs,*res):
    big=c[2] in(1,3,5) and c[3] and c[3][:4] in special and c[0][2]*c[9]>=853
    if a==b: same+=1
    else:
        diff+=1
        if not big: bad+=1; print('UNEXPECTED',c,a,b,sep='\n  ')
print(g,len(cs),'cases, same',same,'changed',diff,'unexpected',bad)
