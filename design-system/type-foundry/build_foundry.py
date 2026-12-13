#!/usr/bin/env python3
from __future__ import annotations
import argparse, json, math, re
from pathlib import Path
from fontTools.ttLib import TTFont
from fontTools.ttLib.tables._g_l_y_f import GlyphCoordinates
from fontTools.ttLib.tables.ttProgram import Program

ROOT=Path(__file__).resolve().parent
ROOTS=["Mora","Kestrel","Luma","Vetra","Kairo","Serein","Auric","Nivra","Solen","Elara","Bruma","Orin","Vireo","Aven","Cinder","Noven","Axiom","Velin","Rune"]
CUTS=[["Sans","balanced humanist interface cut","core"],["Text","compact reading cut with calm rhythm","text"],["UI","small-size optimized interface cut","ui"],["Display","wide expressive headline cut","display"],["Mono","fixed-cell technical cut for code and data","mono"],["Compact","dense-space control and navigation cut","compact"],["Wide","open tracking and spacious display cut","wide"]]

def catalog():
    out=[]
    for ri,root in enumerate(ROOTS):
        rw=(ri%7-3)*0.008; rs=((ri*5)%9-4)*0.006; rh=1+((ri*3)%7-3)*0.006
        for suffix,description,role in CUTS:
            if role=='core': width,shear,height,bow=1+rw,rs,rh,(ri%5-2)*0.002
            elif role=='text': width,shear,height,bow=0.955+rw,rs*0.5,1.015+(ri%3-1)*0.004,(ri%7-3)*0.002
            elif role=='ui': width,shear,height,bow=0.985+rw,rs*0.35,1.035+(ri%4)*0.003,(ri%4-1.5)*0.0015
            elif role=='display': width,shear,height,bow=1.075+rw,rs+0.025,1.02+(ri%3-1)*0.008,(ri%5-2)*0.004
            elif role=='mono': width,shear,height,bow=1+rw*0.25,0,1+(ri%3-1)*0.004,0
            elif role=='compact': width,shear,height,bow=0.84+rw*0.5,rs*0.25,1+(ri%5-2)*0.004,(ri%3-1)*0.001
            else: width,shear,height,bow=1.15+rw,rs+0.012,0.99+(ri%4-1.5)*0.005,(ri%7-3)*0.003
            n=len(out)+1; stem=f'ivhs-{n:03d}-{root.lower()}-{suffix.lower()}'
            out.append({'id':f'IVHS-{n:03d}','family':f'{root} {suffix}','file':stem+'.woff2','ttf_file':stem+'.ttf','description':description,'role':role,'width':round(width,4),'shear':round(shear,4),'height':round(height,4),'bow':round(bow,4)})
    return out

def setname(font,name_id,value):
    font['name'].setName(value,name_id,3,1,0x409); font['name'].setName(value,name_id,1,0,0)

def make_one(source,target,spec):
    font=TTFont(source,recalcBBoxes=True,recalcTimestamp=False)
    if 'fvar' in font:
        from fontTools.varLib.instancer import instantiateVariableFont
        defaults={a.axisTag:a.defaultValue for a in font['fvar'].axes}
        font=instantiateVariableFont(font,defaults,inplace=True,optimize=True)
    glyf=font['glyf']; upm=font['head'].unitsPerEm
    width,shear,height,bow=(spec[k] for k in ('width','shear','height','bow'))
    mono=spec['role']=='mono'; cell=round(upm*0.62); space=round(upm*0.34)
    for name in font.getGlyphOrder():
        glyph=glyf[name]
        try: coords,ends,flags=glyph.getCoordinates(glyf)
        except Exception: continue
        if len(coords):
            pts=[]
            for x,y in coords:
                nx=width*x+shear*y+bow*((y/upm)-0.48)**3*upm*5.0
                ny=height*y
                pts.append((round(nx),round(ny)))
            glyph.coordinates=GlyphCoordinates(pts); glyph.endPtsOfContours=list(ends); glyph.flags=flags
            glyph.numberOfContours=len(ends); glyph.components=[]
            glyph.program=Program(); glyph.program.fromBytecode([]); glyph.recalcBounds(glyf)
            if mono:
                shift=round((cell-(glyph.xMax-glyph.xMin))/2-glyph.xMin)
                glyph.coordinates.translate((shift,0)); glyph.recalcBounds(glyf)
        adv,lsb=font['hmtx'].metrics[name]
        font['hmtx'].metrics[name]=(space if name=='space' and mono else round(adv*width) if not mono else (0 if adv==0 else cell), 0 if mono else round(lsb*width))
    advances=[m[0] for m in font['hmtx'].metrics.values()]
    font['hhea'].advanceWidthMax=max(advances)
    font['OS/2'].xAvgCharWidth=round(sum(advances)/max(1,len(advances)))
    font['OS/2'].usWidthClass=5 if mono else 4 if width<0.94 else 6 if width>1.08 else 5
    family=spec['family']; style='Regular'; post=re.sub(r'[^A-Za-z0-9-]','',family.replace(' ','-'))
    for nid,val in [(1,family),(2,style),(3,f'IVHS Foundry 133 {spec["id"]} Noto Sans derivative'),(4,f'{family} {style}'),(6,f'{post}-{style}'),(16,family),(17,style)]: setname(font,nid,val)
    if 'DSIG' in font: del font['DSIG']
    font['OS/2'].fsSelection|=(1<<6)
    font['head'].macStyle &= ~0b10
    font['post'].italicAngle=0
    target.parent.mkdir(parents=True,exist_ok=True)
    font.flavor=None; font.save(target.with_suffix('.ttf'))
    font.flavor='woff2'; font.save(target)
    font.close()

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('--source',required=True); ap.add_argument('--output',type=Path,default=ROOT/'generated'); ap.add_argument('--limit',type=int,default=133); ap.add_argument('--start',type=int,default=0); args=ap.parse_args()
    src=Path(args.source); items=catalog(); (ROOT/'font-catalog.json').write_text(json.dumps({'foundry':'IVHS Foundry 133','count':133,'master':'Noto Sans Regular','license':'OFL-1.1','fonts':items},ensure_ascii=False,indent=2)+'\\n',encoding='utf-8')
    for spec in items[args.start:args.limit]: make_one(str(src),args.output/spec['file'],spec)
    css=[]
    for spec in items:
        css.append(f'@font-face {{\\n  font-family: "{spec["family"]}";\\n  src: url("./generated/{spec["file"]}") format("woff2");\\n  font-style: normal; font-weight: 400; font-display: swap;\\n}}')
    (ROOT/'ivhs-foundry-fonts.css').write_text('\\n\\n'.join(css)+'\\n',encoding='utf-8')
    print(f'Built {min(args.limit,len(items))-args.start} of 133 fonts')
if __name__=='__main__': main()
