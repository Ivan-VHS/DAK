#!/usr/bin/env python3
"""Generate the DAK Signal 16-role cursor theme."""
from __future__ import annotations
import argparse, json, math, struct
from io import BytesIO
from pathlib import Path
import cairosvg
from PIL import Image, ImageDraw, ImageFont

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/"source"; OUT=ROOT/"dist"; SIZES=(32,48,64); FRAMES=8; DELAY=110
D="#080A0C"; W="#F4F6F3"; Y="#FFD400"; M="#8D9692"
ROLES=[
("default","Указатель",["left_ptr","default","top_left_arrow"],["Arrow"],(10,5),False),
("help","Помощь",["question_arrow","help"],["Help"],(10,5),False),
("working","Работа в фоне",["progress","left_ptr_watch"],["AppStarting"],(10,5),True),
("busy","Занят",["watch","wait"],["Wait"],(32,32),True),
("precision","Точный выбор",["crosshair","tcross"],["Crosshair"],(32,32),False),
("text","Текст",["xterm","text"],["IBeam"],(32,32),False),
("handwriting","Рукопись",["pencil","pen"],["NWPen"],(10,54),False),
("unavailable","Недоступно",["not-allowed","crossed_circle"],["No"],(10,5),False),
("resize-vertical","Изменение высоты",["sb_v_double_arrow","ns-resize","row-resize","size_ver"],["SizeNS"],(32,32),False),
("resize-horizontal","Изменение ширины",["sb_h_double_arrow","ew-resize","col-resize","size_hor"],["SizeWE"],(32,32),False),
("resize-diag-1","Диагональ 1",["fd_double_arrow","nwse-resize","size_fdiag"],["SizeNWSE"],(32,32),False),
("resize-diag-2","Диагональ 2",["bd_double_arrow","nesw-resize","size_bdiag"],["SizeNESW"],(32,32),False),
("move","Перемещение",["fleur","all-scroll","move","size_all"],["SizeAll"],(32,32),False),
("alt-select","Альтернативный выбор",["alias","copy","dnd-copy"],["UpArrow","Pin"],(10,5),False),
("link-select","Ссылка",["pointer","hand","hand1","hand2","pointing_hand"],["Hand"],(15,8),False),
("special","Особый",["dnd-link","person"],["Person"],(31,31),False)]
P=f'<path d="M10 5 L10 46 L20 35 L28 52 L36 48 L28 31 L44 29 Z" fill="{W}" stroke="{D}" stroke-width="5"/><path d="M15 14 L34 27 L25 28 L18 35" fill="none" stroke="{Y}" stroke-width="3"/>'
def artwork(cid,frame=0):
    if cid=="default": return P
    if cid=="help": return P+f'<circle cx="47" cy="14" r="11" fill="{D}" stroke="{W}" stroke-width="2.5"/><circle cx="47" cy="14" r="8" fill="none" stroke="{Y}" stroke-width="2"/><path d="M44 11 Q45 7 49 9 Q53 12 47 16 V18" fill="none" stroke="{W}" stroke-width="2"/><circle cx="47" cy="21" r="1" fill="{Y}"/>'
    if cid in ("working","busy"):
        cx,cy,r1,r2,count=(48,20,8,12,8) if cid=="working" else (32,32,14,20,12)
        tick=[]
        for i in range(count):
            a=math.radians(frame*45+i*360/count); x1,y1=cx+r1*math.cos(a),cy+r1*math.sin(a); x2,y2=cx+r2*math.cos(a),cy+r2*math.sin(a)
            tick.append(f'<path d="M{x1:.2f} {y1:.2f} L{x2:.2f} {y2:.2f}" stroke="{Y if i<4 else M}" stroke-width="3.5" stroke-linecap="round"/>')
        return (P if cid=="working" else "")+f'<circle cx="{cx}" cy="{cy}" r="8" fill="{D}" stroke="{W}" stroke-width="2"/>'+''.join(tick)
    shapes={
"precision":f'<circle cx="32" cy="32" r="20" fill="{D}" stroke="{W}" stroke-width="2.5"/><circle cx="32" cy="32" r="11" fill="none" stroke="{Y}" stroke-width="2.5"/><path d="M32 4 V20 M32 44 V60 M4 32 H20 M44 32 H60" stroke="{W}" stroke-width="4"/><circle cx="32" cy="32" r="3" fill="{Y}"/>',
"text":f'<path d="M32 8 V56 M21 10 H43 M21 54 H43" stroke="{D}" stroke-width="9"/><path d="M32 8 V56" stroke="{W}" stroke-width="5"/><path d="M21 10 H43 M21 54 H43" stroke="{Y}" stroke-width="3"/>',
"handwriting":f'<path d="M9 51 L45 9 Q48 5 52 9 L56 13 Q59 17 55 21 L19 58 L7 61 Z" fill="{W}" stroke="{D}" stroke-width="4"/><path d="M45 10 L57 22 M40 16 L52 28" stroke="{Y}" stroke-width="3"/>',
"unavailable":P+f'<circle cx="43" cy="44" r="14" fill="{D}" stroke="{Y}" stroke-width="3.5"/><path d="M34 53 L52 35" stroke="{W}" stroke-width="4.5"/>',
"resize-vertical":f'<path d="M32 6 V58" stroke="{D}" stroke-width="10"/><path d="M32 6 V58" stroke="{W}" stroke-width="5"/><path d="M32 4 L20 18 H27 V26 H37 V18 H44 Z M32 60 L20 46 H27 V38 H37 V46 H44 Z" fill="{Y}" stroke="{D}" stroke-width="2.5"/>',
"resize-horizontal":f'<path d="M6 32 H58" stroke="{D}" stroke-width="10"/><path d="M6 32 H58" stroke="{W}" stroke-width="5"/><path d="M4 32 L18 20 V27 H26 V37 H18 V44 Z M60 32 L46 20 V27 H38 V37 H46 V44 Z" fill="{Y}" stroke="{D}" stroke-width="2.5"/>',
"resize-diag-1":f'<path d="M9 55 L55 9" stroke="{D}" stroke-width="11"/><path d="M9 55 L55 9" stroke="{W}" stroke-width="5"/><path d="M55 5 L36 8 L48 20 L51 12 L59 9 Z M5 59 L8 40 L20 52 L12 55 L9 63 Z" fill="{Y}" stroke="{D}" stroke-width="2.5"/>',
"resize-diag-2":f'<path d="M9 9 L55 55" stroke="{D}" stroke-width="11"/><path d="M9 9 L55 55" stroke="{W}" stroke-width="5"/><path d="M5 5 L24 8 L12 20 L9 12 L1 9 Z M59 59 L56 40 L44 52 L52 55 L55 63 Z" fill="{Y}" stroke="{D}" stroke-width="2.5"/>',
"move":f'<path d="M32 7 V57 M7 32 H57" stroke="{D}" stroke-width="10"/><path d="M32 7 V57 M7 32 H57" stroke="{W}" stroke-width="5"/><path d="M32 4 L23 15 H29 V23 H35 V15 H41 Z M32 60 L23 49 H29 V41 H35 V49 H41 Z M4 32 L15 23 V29 H23 V35 H15 V41 Z M60 32 L49 23 V29 H41 V35 H49 V41 Z" fill="{Y}" stroke="{D}" stroke-width="2"/>',
"alt-select":P+f'<path d="M44 37 L52 31 L58 37 L52 43 Z" fill="{Y}" stroke="{D}" stroke-width="2.5"/>',
"link-select":f'<path d="M18 52 L12 45 Q8 40 12 36 Q16 32 20 36 L25 41 V20 Q25 14 30 14 Q35 14 35 20 V34 L38 29 Q42 25 46 28 Q49 31 47 35 L43 49 Q41 56 34 58 L24 59 Z" fill="{W}" stroke="{D}" stroke-width="4"/><path d="M25 39 V20 Q25 14 30 14 Q35 14 35 20 V37" fill="none" stroke="{Y}" stroke-width="2.5"/>',
"special":f'<path d="M18 39 C14 29 19 17 30 13 C40 9 50 15 51 25 C55 29 59 31 60 35 C55 38 50 39 46 37 C43 47 33 52 24 48 C20 46 18 43 18 39 Z" fill="{W}" stroke="{D}" stroke-width="4"/><path d="M18 35 C8 32 5 27 7 23 C15 24 21 26 26 30" fill="{Y}" stroke="{D}" stroke-width="3"/><circle cx="42" cy="25" r="2.4" fill="{D}"/><path d="M31 44 Q38 47 44 40" fill="none" stroke="{Y}" stroke-width="2.5"/>'}
    return shapes[cid]
def svg(cid,frame=0):
    source=SRC/(cid+".svg")
    if frame==0 and source.is_file():
        return source.read_text(encoding="utf-8")
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64"><g stroke-linecap="round" stroke-linejoin="round">{artwork(cid,frame)}</g></svg>'
def image(cid,size,frame=0): return Image.open(BytesIO(cairosvg.svg2png(bytestring=svg(cid,frame).encode(),output_width=size,output_height=size))).convert("RGBA")
def make_cur(items):
    directory=[]; data=[]; offset=6+16*len(items)
    for im,hot in items:
        w,h=im.size; rgba=im.convert("RGBA"); pixels=bytearray(); mask=bytearray()
        for yy in range(h-1,-1,-1):
            for xx in range(w):
                r,g,b,a=rgba.getpixel((xx,yy)); pixels.extend((b,g,r,a))
        for yy in range(h-1,-1,-1):
            row=bytearray(((w+31)//32)*4)
            for xx in range(w):
                if rgba.getpixel((xx,yy))[3]==0: row[xx//8]|=1<<(7-xx%8)
            mask.extend(row)
        blob=struct.pack("<IiiHHIIiiII",40,w,h*2,1,32,0,len(pixels)+len(mask),0,0,0,0)+pixels+mask
        hx,hy=round(hot[0]*w/64),round(hot[1]*h/64)
        directory.append(struct.pack("<BBBBHHII",w,h,0,0,hx,hy,len(blob),offset)); data.append(blob); offset+=len(blob)
    return struct.pack("<HHH",0,2,len(items))+b"".join(directory)+b"".join(data)
def make_xcursor(items):
    toc=[]; chunks=[]; offset=16+12*len(items)
    for im,hot,delay in items:
        w,h=im.size; raw=im.convert("RGBA").tobytes(); pixels=bytearray()
        for i in range(0,len(raw),4):
            r,g,b,a=raw[i:i+4]; pixels.extend(struct.pack("<I",(a<<24)|(r<<16)|(g<<8)|b))
        chunk=struct.pack("<IIIIIIIII",36,0xFFFD0002,w,1,w,h,round(hot[0]*w/64),round(hot[1]*h/64),delay)+pixels
        toc.append(struct.pack("<III",0xFFFD0002,w,offset)); chunks.append(chunk); offset+=len(chunk)
    return struct.pack("<IIII",0x72756358,16,1,len(items))+b"".join(toc)+b"".join(chunks)
def riff(tag,payload):
    out=tag+struct.pack("<I",len(payload))+payload
    return out+(b"\0" if len(payload)&1 else b"")
def make_ani(frames):
    n=len(frames); head=struct.pack("<IIIIIIIII",36,n,n,0,0,0,0,6,1)
    body=riff(b"anih",head)+riff(b"rate",struct.pack("<"+"I"*n,*([6]*n)))+riff(b"seq ",struct.pack("<"+"I"*n,*range(n)))
    form=b"ACON"+body+riff(b"LIST",b"fram"+b"".join(riff(b"icon",frame) for frame in frames))
    return b"RIFF"+struct.pack("<I",len(form))+form
def build(preview=False):
    SRC.mkdir(parents=True,exist_ok=True); win=OUT/"windows"; linux=OUT/"linux"/"DAK-Signal"; curs=linux/"cursors"
    win.mkdir(parents=True,exist_ok=True); curs.mkdir(parents=True,exist_ok=True)
    theme={"schema":"dak.cursor-theme.v1","name":"DAK Signal","version":2,"palette":{"black":D,"white":W,"yellow":Y},"sizes":SIZES,"animation":{"frames":FRAMES,"frameDurationMs":DELAY},"cursors":[{"id":i,"name":n,"aliases":a,"windows":wk,"hotspot":hot,"animated":anim} for i,n,a,wk,hot,anim in ROLES]}
    (ROOT/"theme.json").write_text(json.dumps(theme,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
    (linux/"index.theme").write_text("[Icon Theme]\nName=DAK-Signal\nComment=DAK Signal cursor theme\nInherits=Adwaita\nDirectories=cursors\n\n[cursors]\nSize=32\nType=Threshold\nThreshold=8\n",encoding="utf-8")
    for cid,name,aliases,wkeys,hot,animated in ROLES:
        source_file=SRC/(cid+".svg")
        if not source_file.is_file():
            source_file.write_text(svg(cid),encoding="utf-8")
        (win/(cid+".cur")).write_bytes(make_cur([(image(cid,s),hot) for s in SIZES]))
        frames=range(FRAMES) if animated else range(1)
        data=make_xcursor([(image(cid,s,f),hot,DELAY if animated else 0) for f in frames for s in SIZES])
        for alias in aliases: (curs/alias).write_bytes(data)
    for cid in ("working","busy"):
        hot=next(r[4] for r in ROLES if r[0]==cid)
        frames=[make_cur([(image(cid,s,f),hot) for s in SIZES]) for f in range(FRAMES)]
        (win/(cid+".ani")).write_bytes(make_ani(frames))
    (win/"roles.json").write_text(json.dumps({k:f"{i}.{'ani' if anim else 'cur'}" for i,n,a,wk,h,anim in ROLES for k in wk},indent=2)+"\n")
    if preview:
        canvas=Image.new("RGB",(1280,1100),D); draw=ImageDraw.Draw(canvas)
        try: title=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",36); label=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",17)
        except OSError: title=label=ImageFont.load_default()
        draw.text((32,20),"DAK SIGNAL / 16 CURSOR ROLES",font=title,fill=W)
        for ix,(cid,name,*_) in enumerate(ROLES):
            row,col=divmod(ix,4); x,y=32+col*304,90+row*245
            draw.rounded_rectangle((x,y,x+286,y+220),radius=16,fill="#11161A",outline="#414B4D",width=2)
            icon=image(cid,112); canvas.paste(icon,(x+87,y+14),icon)
            draw.text((x+16,y+148),name,font=label,fill=W); draw.text((x+16,y+184),cid.upper(),font=label,fill=Y)
        canvas.save(ROOT/"preview.png")
    print("Built 16 DAK Signal cursor roles.")
if __name__=="__main__":
    parser=argparse.ArgumentParser(); parser.add_argument("--preview",action="store_true"); build(parser.parse_args().preview)
