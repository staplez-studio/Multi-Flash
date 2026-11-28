import re, sys
from PIL import Image, ImageDraw
src = open('/home/claude/pj26-usb-serial-adapter/firmware/font5x7.h').read()
rows = re.findall(r'\{(0x[0-9A-Fa-f]{2}(?:, 0x[0-9A-Fa-f]{2}){4})\}', src)
F5 = [[int(x,16) for x in r.split(', ')] for r in rows]
W, H = 64, 128
px = [[0]*W for _ in range(H)]
def put(x,y,v=1):
    if 0<=x<W and 0<=y<H: px[y][x]=v
def rect(x0,y0,x1,y1,v=1):
    for y in range(y0,y1+1):
        for x in range(x0,x1+1): put(x,y,v)
def text5(x,y,s,v=1):
    for ch in s:
        g = F5[ord(ch)-32]
        for c in range(5):
            for r in range(7):
                if g[c]>>r & 1: put(x+c,y+r,v)
        x += 6
    return x
# small 4x5 font for the pin guide
T = {
 'A':[".X.","X.X","XXX","X.X","X.X"],'C':["XXX","X..","X..","X..","XXX"],'D':["XX.","X.X","X.X","X.X","XX."],
 'G':["XXX","X..","X.X","X.X","XXX"],'I':["XXX",".X.",".X.",".X.","XXX"],'K':["X.X","X.X","XX.","X.X","X.X"],
 'L':["X..","X..","X..","X..","XXX"],'M':["X.X","XXX","XXX","X.X","X.X"],'N':["XX.","X.X","X.X","X.X","X.X"],
 'O':["XXX","X.X","X.X","X.X","XXX"],'R':["XX.","X.X","XX.","X.X","X.X"],'S':["XXX","X..","XXX","..X","XXX"],
 'T':["XXX",".X.",".X.",".X.",".X."],'0':["XXX","X.X","X.X","X.X","XXX"],'1':[".X.","XX.",".X.",".X.","XXX"],
 '3':["XXX","..X","XXX","..X","XXX"],'4':["X.X","X.X","XXX","..X","..X"],'5':["XXX","X..","XXX","..X","XXX"],
 'E':["XXX","X..","XX.","X..","XXX"],'U':["X.X","X.X","X.X","X.X","XXX"],'B':["XX.","X.X","XX.","X.X","XX."],
 'P':["XX.","X.X","XX.","X..","X.."],'W':["X.X","X.X","XXX","XXX","X.X"],'J':["..X","..X","..X","X.X","XXX"],
 '2':["XXX","..X","XXX","X..","XXX"],
 '6':["XXX","X..","XXX","X.X","XXX"],'7':["XXX","..X","..X",".X.",".X."],' ':["...","...","...","...","..."],
}
def text4(x,y,s,v=1):
    for ch in s:
        g=T[ch]
        for r in range(5):
            for c in range(3):
                if g[r][c]=='X': put(x+c,y+r,v)
        x+=4


T['Z']=["XXX","..X",".X.","X..","XXX"]

# 3x4 font for the name only
T4={'S':["XXX","XX.","..X","XXX"],'T':["XXX",".X.",".X.",".X."],'A':[".X.","X.X","XXX","X.X"],'P':["XX.","X.X","XX.","X.."],
    'L':["X..","X..","X..","XXX"],'E':["XXX","XX.","X..","XXX"],'Z':["XXX","..X",".X.","XXX"],'U':["X.X","X.X","X.X","XXX"],
    ' ':["...","...","...","..."],'D':["XX.","X.X","X.X","XX."],'I':["XXX",".X.",".X.","XXX"],'O':["XXX","X.X","X.X","XXX"]}
T4.update({'H':["X.X","XXX","X.X","X.X"],'W':["X.X","X.X","XXX","XXX"],'F':["XXX","XX.","X..","X.."],'C':["XXX","X..","X..","XXX"],'K':["X.X","XX.","XX.","X.X"],'M':["XXX","XXX","X.X","X.X"],'N':["XX.","X.X","X.X","X.X"],
 'R':["XX.","X.X","XX.","X.X"],'X':["X.X",".X.",".X.","X.X"],
 '0':["XXX","X.X","X.X","XXX"],'1':[".X.","XX.",".X.","XXX"],'2':["XXX","..X","X..","XXX"],'3':["XX.",".XX","..X","XX."],
 '4':["X.X","XXX","..X","..X"],'5':["XXX","XX.","..X","XX."],'6':["XXX","X..","XXX","XXX"],'7':["XXX","..X",".X.",".X."]})
def text3(x,y,s,v=1):
    for ch in s:
        g=T4[ch]
        for r in range(4):
            for c in range(3):
                if g[r][c]=='X': put(x+c,y+r,v)
        x+=4
T.update({'+':["...",".X.","XXX",".X.","..."],'-':["...","...","XXX","...","..."],'X':["X.X","X.X",".X.","X.X","X.X"]})
T4.update({'G':["XXX","X..","X.X","XXX"]})
# ===== top zone (black): up arrow, FLASH USB, PJ26 BLUE PILL =====
cx=31
for r in range(3):                                   # small arrow head, rows 1..3
    rect(cx-r,1+r,cx+r+1,1+r)
rect(cx,4,cx+1,6)                                    # stem
text5(5,9,"FLASH USB",1)
text4(4,18,"PJ26 BLUE PILL",1)
# ===== pipe banner, moved down =====
oy=25; BH=7
rect(0,oy,63,oy)                                      # one plain line above the name
rect(0,oy+BH,63,oy+BH)                                # one plain line below it
text3(4,oy+2,"STAPLEZ STUDIO",1)
# ===== lightning-bolt box + big UART =====
ly=oy+BH+3
rect(2,ly,16,ly+20)
m=Image.new('1',(15,21),0); ImageDraw.Draw(m).polygon([(9,1),(3,11),(7,11),(5,19),(12,8),(8,8),(11,1)],fill=1)
for yy in range(21):
    for xx in range(15):
        if m.getpixel((xx,yy)): put(2+xx,ly+yy,0)
G={'U':["X..X","X..X","X..X","X..X","X..X","X..X","XXXX"],'A':[".XX.","X..X","X..X","XXXX","X..X","X..X","X..X"],
   'R':["XXX.","X..X","X..X","XXX.","XX..","X.X.","X..X"],'T':["XXXX",".XX.",".XX.",".XX.",".XX.",".XX.",".XX."]}
def big(x,y,ch,sx=2,sy=3):
    g=G[ch]
    for r,row in enumerate(g):
        for c,cc in enumerate(row):
            if cc=='X': rect(x+c*sx,y+r*sy,x+c*sx+sx-1,y+r*sy+sy-1)
    return x+len(g[0])*sx
x=20
for ch in "UART": x=big(x,ly,ch)+3
text5(11,ly+23,"ADAPTER",1)
# ===== pin guide: two columns hugging the edges, higher up =====
py0=69
pins=["PA12 D+","PA11 D-","PA5 EN","PA4 IO0","PA3 RX","PA2 TX","PB1 SDA","PB0 SCL"]
for i,p in enumerate(pins): text4(32,py0+i*6,p)
rect(30,py0-2,30,py0+46)
# ===== switch hint in the blank space, centred on x=14 =====
text3(7,76,"HOLD",1)
rect(3,84,26,98); rect(4,85,25,97,0)                # button outline
text5(7,88,"SW2",1)                                  # big letters so it reads clearly
text3(3,102,"SWITCH",1)
rect(30,106,30,118,0); text3(0,108,"EMULATOR",1)       # word fits only with a gap in the divider
# ===== very bottom =====
text4(10,123,"USB WAITING",1)
bits=[[px[y][x] for x in range(W)] for y in range(H)]
def pages(b,w,h):
    out=[]
    for p in range(h//8):
        for x in range(w):
            v=0
            for k in range(8):
                if b[p*8+k][x]: v|=1<<k
            out.append(v)
    return out
def arr(name,data,w,h,note):
    L=["  "+", ".join("0x%02X"%v for v in data[i:i+16])+"," for i in range(0,len(data),16)]
    return (f"// {name}  {w} x {h}  {note}\nconst int {name}_width  = {w};\nconst int {name}_height = {h};\n"
            f"const unsigned char {name}[] PROGMEM = {{\n"+"\n".join(L)+"\n};\n\n")
# Board turned a quarter turn clockwise (USB-C went from left to top): panel x = portrait y, panel y = 63 - portrait x
rot=[[bits[x][63-y] for x in range(128)] for y in range(64)]
hdr=("// Staplez Studio Serial adapter splash, portrait. Made by Staplez Studio.\n"
     "// Board mounted with the PJ26's own USB-C at the TOP (turned a quarter turn clockwise from the usual layout).\n"
     +arr("staplez_serial_pipe_portrait_64x128",pages(bits,64,128),64,128,"(mono, SSD1306 vertical pages, LSB=top) - the picture as you see it, upright")
     +arr("staplez_serial_pipe_portrait_for_128x64_panel",pages(rot,128,64),128,64,"(mono, SSD1306 vertical pages, LSB=top) - ready to send to the 128x64 panel when the board is turned clockwise, USB-C at the top"))
open('/mnt/user-data/outputs/staplez_serial_pipe_portrait.h','w').write(hdr)
# ===== preview: whole module as it sits on your desk =====
S=6; PW,PH=128,64
pimg=Image.new('RGB',(PW,PH),(0,0,0))
for y in range(PH):
    for x in range(PW):
        if rot[y][x]: pimg.putpixel((x,y),(110,205,240))
scr=pimg.resize((PW*S,PH*S),Image.NEAREST); dd=ImageDraw.Draw(scr)
for x in range(0,PW*S,S): dd.line([(x,0),(x,PH*S)],fill=(8,18,26))
for y in range(0,PH*S,S): dd.line([(0,y),(PW*S,y)],fill=(8,18,26))
pad=60
bz=Image.new('RGB',(PW*S+2*pad,PH*S+2*pad+44),(38,58,120)); b=ImageDraw.Draw(bz)
b.rounded_rectangle([4,4,bz.width-5,bz.height-5],radius=16,outline=(90,110,180),width=4)
bz.paste(scr,(pad,pad-6))
for cx2,cy2 in [(26,26),(bz.width-26,26),(26,bz.height-26),(bz.width-26,bz.height-26)]:
    b.ellipse([cx2-9,cy2-9,cx2+9,cy2+9],fill=(20,30,70),outline=(120,140,200))
for i,lab in enumerate(["GND","VCC","SCL","SDA"]):
    b.text((bz.width//2-110+i*75,18),lab,fill=(240,200,80))
b.text((pad,bz.height-pad+14),'0.96" SSD1306 128x64',fill=(240,200,80))
b.text((bz.width-pad-180,bz.height-pad+14),"ADDR_SEL: 0x3C (0x78)",fill=(240,200,80))
bz.rotate(-90,expand=True).save('/mnt/user-data/outputs/serial_splash_portrait_preview.png')
print("ok")
