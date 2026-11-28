# Generates the firmware data headers from the approved splash art (pixel-identical, status band left blank for live text).
import re
def load(name):
    src=open(name).read()
    src=src.replace('text4(10,123,"USB WAITING",1)','pass')       # live status text is drawn by the firmware
    src=src[:src.index("def pages")]
    ns={}; exec(src,ns); return ns
def pages(b,w,h):
    out=[]
    for p in range(h//8):
        for x in range(w):
            v=0
            for k in range(8):
                if b[p*8+k][x]: v|=1<<k
            out.append(v)
    return out
def panel(bits): return pages([[bits[x][63-y] for x in range(128)] for y in range(64)],128,64)
def emit(path,title,data):
    L=["  "+", ".join("0x%02X"%v for v in data[i:i+16])+"," for i in range(0,len(data),16)]
    open(path,'w').write(f"/* {title}\n * 128x64 panel pages (SSD1306/SH1106 vertical bytes, LSB = top), board turned a quarter turn clockwise, USB-C at the top.\n"
      " * Generated from the Staplez Studio splash art; the bottom status line is left empty and drawn live by the firmware. */\n"
      "static const uint8_t splash_art[1024] = {\n"+"\n".join(L)+"\n};\n")
R='/home/claude/pj26-dual-firmware/'
a=load('portrait3.py'); b=load('portrait2.py')
emit(R+'adapter/splash_art.h','Serial adapter pin guide (UART ADAPTER).',panel(a['bits']))
emit(R+'usbi/USBi/splash_art.h','USBi pin guide.',panel(b['bits']))
# fonts: final 3x5 and 3x4 tables as used by the previews (+ a few extra letters for the new screens)
T=dict(a['T']); T4=dict(a['T4'])
T.update({'8':["XXX","X.X","XXX","X.X","XXX"],'9':["XXX","X.X","XXX","..X","XXX"],'.':["...","...","...","...",".X."]})
T.update({'F':["XXX","X..","XX.","X..","X.."],'H':["X.X","X.X","XXX","X.X","X.X"],'V':["X.X","X.X","X.X","X.X",".X."],
          'Y':["X.X","X.X",".X.",".X.",".X."],':':["...",".X.","...",".X.","..."],'!':[".X.",".X.",".X.","...",".X."],'%':["X.X","..X",".X.","X..","X.X"]})
def row(s): return sum((1<<(2-i)) for i,ch in enumerate(s) if ch=='X')
def tab(D,rows,name):
    out=[]
    for c in range(32,91):
        g=D.get(chr(c))
        out.append("  {"+", ".join(str(row(g[r])) if g else "0" for r in range(rows))+"}, /* '%s' */"%(chr(c) if chr(c)!='\\' else 'bs'))
    return f"static const uint8_t {name}[59][{rows}] = {{\n"+"\n".join(out)+"\n};\n"
open(R+'common/pg_font.h','w').write("/* pg_font.h - small pixel fonts of the Staplez Studio screens. ASCII 32..90, one byte per row, bit 2 = left pixel.\n * 3x5: the pin-guide font. Letters not drawn here are blank. */\n#pragma once\n#include <stdint.h>\n"+tab(T,5,"pg_g5"))
print(sorted(T), sorted(T4))
