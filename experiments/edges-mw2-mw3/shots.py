from run import *
from PIL import Image,ImageDraw
import numpy as np,sys
D=4
def tex(g,n):
    m={'hud_javelin_bg':'hud_javelin_bg','gasmask_overlay':'gasmask_overlay','mw2_main_cloud_overlay':'menu_cloud_overlay','mw2_main_sp_image':'menu_sp_image','mw2_main_co_image':'menu_co_image','animbg_blur_back':'bg_blur_back','animbg_blur_front':'bg_blur_front','animbg_blur_fogscroll':'bg_blur_fogscroll','background_image':'background_image','background_image_blur_less':'background_image_blur_less'}
    if n in('white','$white'): return None
    return np.asarray(Image.open(f'img{g[2]}_{m[n]}.png').convert('RGBA')).astype(np.float32)/255
def draw(cv,g,q):
    x,y,w,h,s0,t0,s1,t1,col,n=q; H,W=cv.shape[:2]
    x,y,w,h=[v/D for v in(x,y,w,h)]
    X=np.arange(W)+.5; Y=np.arange(H)+.5
    ix=np.where((X>=x)&(X<x+w))[0]; iy=np.where((Y>=y)&(Y<y+h))[0]
    if not len(ix) or not len(iy): return
    t=tex(g,n); c=np.array(col,np.float32)
    if t is None: px=np.ones((len(iy),len(ix),4),np.float32)
    else:
        s=s0+(s1-s0)*(X[ix]-x)/w; v=t0+(t1-t0)*(Y[iy]-y)/h
        px=t[np.clip((v*t.shape[0]).astype(int),0,t.shape[0]-1)][:,np.clip((s*t.shape[1]).astype(int),0,t.shape[1]-1)]
    px=px*c; a=px[...,3:4]; r=np.ix_(iy,ix)
    cv[r]=cv[r]*(1-a)+px[...,:3]*a
def shot(G,g,items,bg,name,size=(5120,1440)):
    G.size(*size); W,H=size[0]//D,size[1]//D
    if bg is None: cv=np.zeros((H,W,3),np.float32)
    else: cv=np.asarray(Image.open(bg).convert('RGB').resize((W,H))).astype(np.float32)/255
    for it in items:
        for q in G.paint(*it): draw(cv,g,q)
    Image.fromarray((np.clip(cv,0,1)*255).astype(np.uint8)).save(name)
A=(-427,-240,854,480); B=(-426.6665,-240,853.333,480); O=(0,0,0,0); I=(1,1,1,1)
SC='mw3menu.png'
sets={
 'mw2':{'jav':([(A,(2,2),3,'hud_javelin_bg',I)],SC),'gas':([(A,(2,2),3,'gasmask_overlay',I)],'mw2menu.png'),
        'menu':([(A,(2,2),3,'mw2_main_sp_image',I),((-256,0,1708,480),(0,0),3,'mw2_main_cloud_overlay',(1,1,1,.5)),((-695,0,1708,480),(0,0),3,'mw2_main_cloud_overlay',(1,1,1,.5))],None),
        'levels':([((-107,0,854,480),(0,0),3,'animbg_blur_back',I),((-407,0,1708,480),(0,0),3,'animbg_blur_fogscroll',I),((-107,0,854,480),(0,0),3,'animbg_blur_front',I)],None),
        'tint':([(A,(2,2),3,'white',(0,0,0,.4))],'mw2menu.png')},
 'mw3':{'jav':([(A,(2,2),3,'hud_javelin_bg',I)],'mw2menu.png'),
        'menu':([(B,(2,2),3,'background_image',I),((-256,0,1708,480),(0,0),3,'mw2_main_cloud_overlay',(.35,.35,.35,1)),((-695,0,1708,480),(0,0),3,'mw2_main_cloud_overlay',(.35,.35,.35,1))],None)}}
import os; os.makedirs('out',exist_ok=True)
if __name__=='__main__':
    g=sys.argv[1]
    for ed in(0,1):
        G=Game(g,bool(ed))
        for k,(it,bg) in sets[g].items():
            shot(G,g,it,bg,f'out/{g}-{k}-{ed}.png')
            if ed:
                shot(G,g,it,None,f'out/{g}-{k}-21.png',(3440,1440)); 
        if ed:
            for k,(it,bg) in sets[g].items(): G.size(2560,1440); print(k,[tuple(round(v,2) for v in q[:8])+(q[9],) for i in it for q in G.paint(*i)])
        G.free()
