import json,math,random,html
W,H=1280,740
DR=[('Kick','Sparkle',.7),('Snare','Tamagotchi',.76),('Clap','Bubblegum',.6),('Closed hat','Sparkle',.55),('Open hat','Lip Gloss',.5),('Toms','Crunch',.66),('Cymbals','Rave Kitty',.45),('Percussion','Sparkle',.72),('Glitch','Flip Phone',.58),('Break loop','Slushie',.4)]
KITS=['Sparkle','Rave Kitty','Crunch','Bubblegum','Flip Phone','Lip Gloss','Slushie','Tamagotchi']
FX=[('Loud',.4),('Sparkle',.55),('Nightcore',.3),('Crush',.12),('Pump',.35),('Space',.2),('Chop',0),('Alive',.1)]
SEC=[('Intro',2),('Verse',4),('Chorus',4),('Fill',4),('Break',2),('Ending',2)]
d=json.load(open('/tmp/work/r6/data.json')); fam=d['fam'][0]
ROW=dict(K=6,S=5,C=4,H=2,O=3,T=4.5,Y=0,R=0,P=1,b=5.5)
def notes(i,w,h,col):
    b=fam['b'][i]; L=b['n']*16; s=set()
    for x in b['h']: s.add((round(x[0]/L*w,1),round(ROW[x[1][0]]*h/7,1)))
    return f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}" aria-hidden="true"><path fill="{col}" d="'+''.join(f'M{a} {y}h1.4v{h/7-1.2:.1f}h-1.4z' for a,y in sorted(s))+'"/></svg>'
def page(name,title,fonts,root,body):
    s=f'''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>{title}</title>
<script src="./support.js"></script>
</head>
<body>
<x-dc>
<helmet>
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?{fonts}&display=swap">
<style>
body{{margin:0}}
button{{font:inherit;color:inherit;border:0;padding:0;background:none;cursor:pointer}}
</style>
</helmet>
<div style="position:relative;width:{W}px;height:{H}px;overflow:hidden;box-sizing:border-box;{root}">
{body}
</div>
</x-dc>
<script type="text/x-dc" data-dc-script data-props='{{"$preview":{{"width":{W},"height":{H}}}}}'>
class Component extends DCLogic {{
renderVals() {{ return {{}}; }}
}}
</script>
</body>
</html>
'''
    open(f'project/{name}.dc.html','w').write(s)
def box(x,y,w,h,style,inner='',tag='div',extra=''): return f'<{tag} {extra} style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;box-sizing:border-box;{style}">{inner}</{tag}>'
def btn(x,y,w,h,style,inner,label=''): return box(x,y,w,h,style,inner,'button',f'type="button" aria-label="{label}"' if label else 'type="button"')
def svg(x,y,w,h,inner,vb=None): return f'<svg style="position:absolute;left:{x}px;top:{y}px" width="{w}" height="{h}" viewBox="{vb or f"0 0 {w} {h}"}" aria-hidden="true">{inner}</svg>'
def star(cx,cy,R,r,n,rot=-90): return 'M'+'L'.join(f'{cx+(R if i%2==0 else r)*math.cos(math.radians(rot+i*180/n)):.1f} {cy+(R if i%2==0 else r)*math.sin(math.radians(rot+i*180/n)):.1f}' for i in range(2*n))+'Z'
def tiles(x0,y,tw,th,gap,sg,fn,lab):
    o='';x=x0;i=0
    for s,n in SEC:
        o+=lab(s,x)
        for k in range(n): o+=fn(x,y,tw,th,i,k+1,i==6); x+=tw+gap; i+=1
        x+=sg-gap
    return o
def face(cx,cy,c,s=1,mouth='smile'):
    m=f'M{cx-4*s} {cy+3*s}q{4*s} {5*s} {8*s} 0' if mouth=='smile' else f'M{cx-3*s} {cy+5*s}a{3*s} {3*s} 0 1 1 {6*s} 0a{3*s} {3*s} 0 1 1 {-6*s} 0'
    return f'<circle cx="{cx-9*s}" cy="{cy}" r="{2.6*s}" fill="{c}"/><circle cx="{cx+9*s}" cy="{cy}" r="{2.6*s}" fill="{c}"/><path d="{m}" fill="none" stroke="{c}" stroke-width="{2*s}" stroke-linecap="round"/><ellipse cx="{cx-14*s}" cy="{cy+5*s}" rx="{3.6*s}" ry="{2.2*s}" fill="#ff5c8a" opacity=".55"/><ellipse cx="{cx+14*s}" cy="{cy+5*s}" rx="{3.6*s}" ry="{2.2*s}" fill="#ff5c8a" opacity=".55"/>'


K='#0b0508'; P='#ff2f7d'; L='#ffa6c6'; D='#b8104f'; F="'Fredoka',sans-serif"
def circ(x,y,R,cs): return ''.join(f'<circle cx="{x}" cy="{y}" r="{R*q:.1f}" fill="{c}"/>' for q,c in cs)
TG=lambda x,y,R:circ(x,y,R,((1,'#fff'),(.9,K),(.72,'#fff'),(.62,P),(.36,'#fff'),(.2,K)))        # target, light
TD=lambda x,y,R:circ(x,y,R,((1,K),(.86,P),(.7,K),(.5,'#fff'),(.36,P),(.16,K)))
def st(x,y,R,fill=K,rim='#fff',rot=-90,b=5): p=star(x,y,R,R*.46,5,rot); return f'<path d="{p}" fill="{K}" stroke="{K}" stroke-width="{b*2+5}" stroke-linejoin="round"/><path d="{p}" fill="{fill}" stroke="{rim}" stroke-width="{b*2}" stroke-linejoin="round"/><path d="{p}" fill="{fill}" stroke="{fill}" stroke-width="2" stroke-linejoin="round"/>'
def curl(x,y,s,f=1,c=K):
    v=[('M0 0C-14 -50 -4 -100 34 -118C66 -132 92 -108 82 -84C74 -66 50 -70 52 -88C54 -98 66 -98 68 -90',10),('M-6 -44C-20 -74 -52 -76 -56 -54C-58 -38 -38 -32 -34 -46',7),('M4 -84C-2 -116 -26 -124 -36 -108C-42 -96 -28 -88 -22 -98',6),('M0 -22C22 -44 48 -40 48 -22C46 -10 32 -12 34 -22',6),('M40 -120C52 -140 74 -144 86 -138',5),('M-8 -60L-22 -64M10 -100L4 -114M64 -122L70 -134',4)]
    return f'<g transform="translate({x} {y}) scale({s*f} {s})" fill="none" stroke="{c}" stroke-linecap="round">'+''.join(f'<path d="{d}" stroke-width="{w}"/>' for d,w in v)+'</g>'
def city(y,seed,lo,hi,c):
    r=random.Random(seed); d=f'M0 {H}V{y}'; x=0
    while x<W:
        w=r.choice((14,18,24,30,38)); h=r.randint(lo,hi); d+=f'V{y-h}'
        if r.random()<.22: d+=f'h{w/2-1}v-{r.randint(8,18)}h2V{y-h}h{w/2-1}'
        else: d+=f'h{w}'
        x+=w
    return f'<path d="{d}V{H}Z" fill="{c}"/>'
Y1,Y2,Y3,YB=130,290,452,624; X0,SX=150,172; CX,CY=1118,210
LINE=f'M-30 40C-10 110 40 {Y1} 110 {Y1}H930C985 {Y1} 990 92 1118 92A118 118 0 0 1 1118 328C1010 328 985 {Y2} 930 {Y2}H112A81 81 0 0 0 112 {Y3}H1196C1290 {Y3} 1300 {YB} 1190 {YB}H-30'
g=f'<defs><linearGradient id="a" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ff5c98"/><stop offset=".45" stop-color="{P}"/><stop offset=".74" stop-color="{D}"/></linearGradient></defs><path fill="url(#a)" d="M0 0h{W}v{H}H0z"/>'
# quiet circles in the background, one tint apart
for x,y,R in ((250,205,120),(610,380,150),(960,470,120),(60,470,90),(760,60,110),(1230,390,110)): g+=''.join(f'<circle cx="{x}" cy="{y}" r="{R*q:.0f}" fill="none" stroke="#ff7eae" stroke-width="{w}" opacity=".5"/>' for q,w in ((1,4),(.8,14),(.5,8),(.25,20)))
# halftone where pink turns to black
for j in range(10):
    for i in range(W//12+1): g+=f'<circle cx="{i*12+(j%2)*6}" cy="{420+j*10}" r="{.6+j*.4:.1f}" fill="{K}"/>'
back=g+f'<path d="M0 526H{W}V{H}H0Z" fill="{K}"/>'
g+=city(530,5,8,62,K)+f'<path d="M0 526H{W}V{H}H0Z" fill="{K}"/>'
g+=TG(322,24,62)+TD(420,-6,40)+TD(1000,14,46)+TG(1256,120,44)+TD(1262,250,30)+TG(16,212,46)
mark=len(g)
g+=curl(980,436,1.08)+curl(972,436,.6,-1)
# the line: loose threads around one thick band
for k,(dy,w) in enumerate(((-16,1.6),(-11,1.6),(11,1.6),(17,1.6))): g+=f'<path d="{LINE}" transform="translate({dy*.7:.0f} {dy})" fill="none" stroke="#fff" stroke-width="{w}" opacity=".85"/>'
g+=f'<path d="{LINE}" fill="none" stroke="{K}" stroke-width="17"/><path d="{LINE}" fill="none" stroke="#fff" stroke-width="10"/>'
end=len(g)
g+=st(960,214,30,K,'#fff',-80)+st(996,176,17,P,'#fff',-100,4)+st(925,180,13,'#fff',K,-70,2)
g+=TD(CX,CY,106)
for i in range(5): g+=st(X0+i*SX,Y1,25)+st(X0+(4-i)*SX,Y2,25)
g+=st(1090,Y3,31,P)+st(1194,Y3,31,P)
for i in range(8): g+=f'<circle cx="{X0+i*116}" cy="{Y3}" r="33" fill="{K}"/><circle cx="{X0+i*116}" cy="{Y3}" r="30" fill="#fff"/><circle cx="{X0+i*116}" cy="{Y3}" r="19" fill="{K}"/>'
knobs=''.join(f'<circle cx="{X0+i*116}" cy="{Y3}" r="33" fill="{K}"/><circle cx="{X0+i*116}" cy="{Y3}" r="30" fill="#fff"/><circle cx="{X0+i*116}" cy="{Y3}" r="19" fill="{K}"/>' for i in range(8))
def out(n,x): open(n,'w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">'+x+'</svg>')
out('back.svg',back.replace('.74" stop-color','.74" stop-color')); out('front.svg',g[mark:end]+knobs); open('line.txt','w').write(LINE)
b=svg(0,0,W,H,g)
def ot(x,y,w,h,px,s,c='#fff',o=K,sw=6,al='center'): return box(x,y,w,h,f'font:700 {px}px/{h}px {F};color:{c};-webkit-text-stroke:{sw}px {o};paint-order:stroke fill;text-align:{al};white-space:nowrap',s)      # words with a border
def t(x,y,w,h,px,s,c=K,al='center',wt=600): return box(x,y,w,h,f'font:{wt} {px}px/{h}px {F};color:{c};text-align:{al};white-space:nowrap',s)
AR=lambda d,c='#fff',z=14:f'<svg width="{z}" height="{z}" viewBox="0 0 16 16" aria-hidden="true" style="display:block;margin:auto"><path d="{"M11 2L5 8l6 6" if d<0 else "M5 2l6 6-6 6"}" fill="none" stroke="{c}" stroke-width="3.6" stroke-linecap="round" stroke-linejoin="round"/></svg>'
b+=ot(24,2,300,62,58,'konfekte','#fff',K,11,'left')
def picker(x,w,a,s,n): return box(x,10,w,46,f'background:#fff;border:4px solid {K};border-radius:23px')+btn(x+7,17,32,32,f'background:{K};border-radius:16px',AR(-1),'previous '+n)+btn(x+w-39,17,32,32,f'background:{K};border-radius:16px',AR(1),'next '+n)+btn(x+42,12,w-84,42,f'text-align:center;color:{K}',f'<span style="display:block;font:700 18px/20px {F}">{a}</span><span style="display:block;font:500 13px/15px {F}">{s}</span>')
b+=picker(396,246,'my mix','drum kit','drum kit')+picker(656,246,'idol sprint','groove, 170 bpm','groove')
b+=btn(1040,10,96,46,f'background:{K};border:4px solid #fff;border-radius:23px;color:#fff;font:700 16px/1 {F}','settings')+btn(1146,10,108,46,f'background:#fff;border:4px solid {K};border-radius:23px;color:{K};font:700 21px/1 {F}','play')
lock=lambda on:f'<svg width="13" height="16" viewBox="0 0 14 17" aria-hidden="true" style="display:block;margin:auto"><path d="M3.5 8V5a3.5 3.5 0 0 1 7 0v{"3" if on else "0"}" fill="none" stroke="{"#fff" if on else K}" stroke-width="2.4"/><rect x="1" y="7.5" width="12" height="9" rx="2.5" fill="{"#fff" if on else K}"/></svg>'
for i,(n,k,v) in enumerate(DR):
    n='breakbeat' if i==9 else n
    x,y=(X0+i*SX,Y1) if i<5 else (X0+(i-5)*SX,Y2); lk=i in(0,7)
    b+=btn(x-34,y-34,68,68,'','',f'{n} settings')+ot(x-85,y+28,170,26,20,n.lower())
    b+=box(x-76,y+56,124,28,f'background:#fff;border:3px solid {K};border-radius:14px')+btn(x-73,y+59,24,22,'',AR(-1,K,11),f'{n}, previous kit')+btn(x+21,y+59,24,22,'',AR(1,K,11),f'{n}, next kit')+t(x-52,y+57,76,26,14,k.lower())
    b+=btn(x+52,y+56,28,28,f'background:{K if lk else L};border:3px solid {K};border-radius:14px',lock(lk),('unlock ' if lk else 'lock ')+n)
    b+=box(x-76,y+91,156,10,f'background:{K};border-radius:5px')+box(x-73,y+94,round(150*v),4,'background:#fff;border-radius:2px')+box(x-83+round(148*v),y+87,18,18,f'background:#fff;border:4px solid {K};border-radius:9px')
v=.6; b+=svg(CX-80,CY-80,160,160,f'<circle cx="80" cy="80" r="70" fill="{K}"/><circle cx="80" cy="80" r="60" fill="none" stroke="#4a1c30" stroke-width="11"/><circle cx="80" cy="80" r="60" fill="none" stroke="#fff" stroke-width="11" stroke-linecap="round" stroke-dasharray="{2*math.pi*60*v:.1f} 900" transform="rotate(-90 80 80)"/>')+ot(CX-60,CY-40,120,30,25,'chaos',P,'#fff',5)+t(CX-60,CY-10,120,46,44,'60','#fff','center',700)
b+=ot(1000,346,240,22,16,'break loop','#fff',K,5)+box(1030,370,180,32,f'background:#fff;border:3px solid {K};border-radius:16px')+btn(1034,374,26,24,'',AR(-1,K,12),'previous break loop')+btn(1180,374,26,24,'',AR(1,K,12),'next break loop')+t(1062,371,116,30,15,'sprinkles')
for i,(n,v) in enumerate(FX):
    x=X0+i*116; a=-135+270*v
    b+=svg(x-33,Y3-33,66,66,f'<path d="M33 13.5V7" stroke="{P}" stroke-width="7" stroke-linecap="round" transform="rotate({a:.0f} 33 33)"/>')+t(x-20,Y3-10,40,20,15,str(round(v*100)),'#fff','center',700)+ot(x-58,Y3+35,116,24,18,n.lower(),'#fff',K,6)
for x,n in ((1090,'dice'),(1194,'new chaos')): b+=btn(x-40,Y3-38,80,76,'','',n)+ot(x-60,Y3+35,120,24,18,n,'#fff',K,6)
def ti(x,y,w,h,i,k,on): return btn(x,y,w,h,f'background:{"#fff" if on else P};border:4px solid {K};border-radius:14px;box-shadow:0 0 0 {4 if on else 3}px {P if on else "#fff"}',f'<span style="position:absolute;left:7px;top:2px;font:700 15px/18px {F};color:{K}">{k}</span><span style="position:absolute;left:4px;top:21px">{notes(i,42,64,K)}</span>',f'block {k}')
b+=tiles(37,572,57,100,7,21,ti,lambda s,x:ot(x-2,539,130,26,20,s.lower(),'#fff',P,0,'left'))
b+=t(34,694,800,24,15,'click a block to hear it. drag it onto a track to use it.',L,'left',500)
page('Main','Konfekte window','family=Fredoka:wght@500;600;700',f"background:{P};font-family:{F}",b)
json.dump({"v":3,"createdOnFiles":{"v":1,"at":"2026-12-30T07:20:00Z"},"title":"Konfekte window designs","launch":{"view":"canvas"},"pages":[],"boards":{"Main.dc.html":{"x":0,"y":0,"w":W,"h":H,"title":"Konfekte"}},"order":["Main.dc.html"],"notes":{},"designSystems":[]},open('project/canvas.json','w'))
