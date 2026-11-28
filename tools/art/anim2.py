import re, math, sys
from PIL import Image, ImageDraw
# helpers (fonts + drawing) and the finished serial splash from portrait3.py
src=open('portrait3.py').read()
cut=src.index("# ===== top zone")
ns={}
exec(src[:cut], ns)
exec(src, {})                                   # just to rebuild the main splash bits
ns2={}
exec(src, ns2)
MAIN=ns2['bits']                                # finished 64x128 serial splash
ns['T'].update({'8':["XXX","X.X","XXX","X.X","XXX"],'9':["XXX","X.X","XXX","..X","XXX"],'.':["...","...","...","...",".X."]})
put,rect,text5,text4,text3=ns['put'],ns['rect'],ns['text5'],ns['text4'],ns['text3']
W,H=64,128
def clear(): ns['px']=[[0]*W for _ in range(H)]
def sparkle(cx,cy,t):
    pts=[(0,0),(1,0),(-1,0),(0,1),(0,-1)] if t%2==0 else [(0,0),(1,1),(-1,-1),(1,-1),(-1,1),(2,0),(-2,0),(0,2),(0,-2)]
    for dx,dy in pts: put(cx+dx,cy+dy,1)
def outline(x0,y0,x1,y1):
    rect(x0,y0,x1,y1); rect(x0+1,y0+1,x1-1,y1-1,0)
def monitor(f,active,my):
    # small desktop computer, 11 rows tall
    rect(22,my,41,my+8); rect(24,my+2,39,my+6,0)
    for k in range(2):
        off=(f//2+k*3)%5 if active else 0
        for x in range(25+off%2,38,5): rect(x,my+3+k*2,min(x+2,38),my+3+k*2,1)
    if active and (f//3)%2==0: rect(36,my+5,38,my+5)
    rect(30,my+9,33,my+9); rect(26,my+10,37,my+10)
def pipe_seg(y0,y1):
    rect(26,y0,37,y0+2)
    rect(29,y0+3,29,y1-3); rect(34,y0+3,34,y1-3)
    rect(26,y1-2,37,y1)
    rect(27,y0+1,28,y0+1,0); rect(35,y0+1,36,y0+1,0)
def packet(cy):
    for dy,(a,b) in enumerate([(1,2),(0,3),(0,3),(1,2)]):
        for x in range(30+a,30+b+1): put(x,cy-2+dy,1)
def device(y0,lit,f):
    # OUR device (Blue Pill) in the middle of the pipe
    outline(14,y0,49,y0+27)
    rect(26,y0,37,y0+3); rect(28,y0+1,35,y0+2,0)           # USB-C in
    rect(26,y0+24,37,y0+27); rect(28,y0+25,35,y0+26,0)     # data out
    for y in range(y0+5,y0+23,3): put(14,y,1); put(49,y,1); put(13,y,1); put(50,y,1)
    outline(24,y0+8,39,y0+19)
    if lit: rect(26,y0+10,37,y0+17)
    else:
        for x in range(26,38,2): put(x,y0+13,1)
    outline(43,y0+5,47,y0+9)
    if lit: rect(44,y0+6,46,y0+8)
    put(17,y0+5,1); put(18,y0+5,1)
def target(y0,hit,done):
    outline(18,y0,45,118)
    rect(26,y0,37,y0+3); rect(28,y0+1,35,y0+2,0)
    for y in range(y0+5,118,3): put(18,y,1); put(45,y,1); put(17,y,1); put(46,y,1)
    outline(24,y0+6,39,y0+15)
    if hit: rect(26,y0+8,37,y0+13)
    if done:
        for (x,y) in [(27,109),(28,110),(29,111),(30,110),(31,109),(32,108),(33,107),(34,106)]: put(x,y,1); put(x,y+1,1)
    outline(39,y0+17-1,43,y0+17+1) if False else None
def frame_flash(f,loop=40,kb=0):
    clear()
    text5(8,3,"FLASHING",1)
    text4(6,12,"DO NOT UNPLUG",1)
    monitor(f,True,20)
    pipe_seg(33,52); dy0=53
    device(dy0,False,f)   # redrawn below if lit
    pipe_seg(81,98)
    L=27; lit=False; hit=False
    for k in range(3):
        t=(f*2+k*9)%L
        if t<11: packet(38+t)
        elif t<17: lit=True
        else:
            cy=88+(t-17)*1; 
            if cy<=93: packet(cy)
            if cy>=91: hit=True
    if lit:
        clear_dev=True
        device(dy0,True,f)
    target(99,hit,False)
    text4(10,121,"SENT %03d KB"%kb,1)
    return [[ns['px'][y][x] for x in range(W)] for y in range(H)]
def frame_done(f):
    clear()
    text5(5,3,"ALL DONE!",1)
    text5(2,13,"DISCONNECT",1)
    text5(14,22,"DEVICE",1)
    monitor(f,False,30)
    pipe_seg(42,54)
    device(55,False,f)
    pipe_seg(83,98)
    target(99,False,True)
    for k,(sx,sy) in enumerate([(7,100),(56,104),(8,115),(55,92)]):
        if (f//2+k)%3==0: sparkle(sx,sy,f//2+k)
    return [[ns['px'][y][x] for x in range(W)] for y in range(H)]
# ---- render to panel + bezel, same as the earlier previews ----
S=4; pad=44
def shot(bits):
    rot=[[bits[x][63-y] for x in range(128)] for y in range(64)]
    pimg=Image.new('RGB',(128,64),(0,0,0))
    for y in range(64):
        for x in range(128):
            if rot[y][x]: pimg.putpixel((x,y),(110,205,240))
    scr=pimg.resize((128*S,64*S),Image.NEAREST); dd=ImageDraw.Draw(scr)
    for x in range(0,128*S,S): dd.line([(x,0),(x,64*S)],fill=(8,18,26))
    for y in range(0,64*S,S): dd.line([(0,y),(128*S,y)],fill=(8,18,26))
    bz=Image.new('RGB',(128*S+2*pad,64*S+2*pad+30),(38,58,120)); b=ImageDraw.Draw(bz)
    b.rounded_rectangle([3,3,bz.width-4,bz.height-4],radius=12,outline=(90,110,180),width=3)
    bz.paste(scr,(pad,pad-4))
    for cx,cy in [(20,20),(bz.width-20,20),(20,bz.height-20),(bz.width-20,bz.height-20)]:
        b.ellipse([cx-7,cy-7,cx+7,cy+7],fill=(20,30,70),outline=(120,140,200))
    for i,lab in enumerate(["GND","VCC","SCL","SDA"]):
        b.text((bz.width//2-75+i*50,12),lab,fill=(240,200,80))
    return bz.rotate(-90,expand=True)
frames=[];durs=[]
for f in range(66):  frames.append(shot(frame_flash(f,66,kb=f*5))); durs.append(80)
for f in range(24):  frames.append(shot(frame_done(f))); durs.append(120)
for f in range(12):  frames.append(shot(MAIN)); durs.append(150)
frames[0].save('/mnt/user-data/outputs/flash_sequence_preview.gif',save_all=True,append_images=frames[1:],duration=durs,loop=0,optimize=True)
shot(frame_flash(20,66,kb=100)).save('/mnt/user-data/outputs/flash_screen_preview.png')
shot(frame_done(2)).save('/mnt/user-data/outputs/done_screen_preview.png')
print(len(frames))
