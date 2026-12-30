import zipfile,struct,io
from PIL import Image
R='R:/SteamLibrary/steamapps/common/Call of Duty Modern Warfare %d/main/%s'
def load(g,iwd,name):
    d=zipfile.ZipFile(R%(g,iwd)).read('images/'+name+'.iwi')
    v=d[3]; fmt=d[8]; w,h=struct.unpack_from('<2H',d,10); print(name,'v',v,'fmt',fmt,'flags',hex(struct.unpack_from('<I',d,4)[0]),w,h,len(d))
    body=d[32:]
    if fmt==2: im=Image.frombytes('RGB',(w,h),body[:w*h*3],'raw','BGR')
    elif fmt==1: im=Image.frombytes('RGBA',(w,h),body[:w*h*4],'raw','BGRA')
    else:
        cc={11:b'DXT1',12:b'DXT3',13:b'DXT5'}[fmt]; n=(w+3)//4*((h+3)//4)*(8 if fmt==11 else 16)
        hd=struct.pack('<4s7I44x2I4s5I4I4x',b'DDS ',124,0x81007,h,w,n,0,1,32,4,cc,0,0,0,0,0,0x1000,0,0,0)
        im=Image.open(io.BytesIO(hd+body[-n:])).convert('RGBA')
    return im
if __name__=='__main__':
    for g,i,n in((3,'iw_00.iwd','background_image'),(3,'iw_00.iwd','background_image_blur_less'),(3,'iw_02.iwd','menu_cloud_overlay'),(3,'iw_02.iwd','hud_javelin_bg'),(2,'iw_01.iwd','hud_javelin_bg'),(2,'iw_01.iwd','gasmask_overlay'),(2,'iw_00.iwd','bg_blur_back'),(2,'iw_00.iwd','bg_blur_front'),(2,'iw_00.iwd','bg_blur_fogscroll'),(2,'iw_01.iwd','menu_cloud_overlay')):
        im=load(g,i,n); im.save(f'img{g}_{n}.png')
        if im.mode=='RGBA': 
            a=im.split()[3]; w,h=im.size; px=im.load()
            print('  edge left mid',px[0,h//2],px[3,h//2],px[w-1,h//2],'top',px[w//2,0],'corner',px[0,0],'alpha',a.getextrema())
