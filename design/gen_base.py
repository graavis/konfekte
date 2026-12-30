import json,math,random,html
W,H=1200,700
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

# ================= A: the candy box
CH='#4a1626'; RED='#e3123f'
KC=dict(zip(KITS,[('#ff8fc0','#ffd3e6'),('#a98bff','#ddd0ff'),('#ff5a3c','#ffc2a8'),('#ff6fb5','#ffc4e2'),('#4fc3f0','#c4edff'),('#ff4f7d','#ffb9ca'),('#5fd6c0','#c9f7ec'),('#ffcf33','#fff1b0')]))
def candy(i,kit):
    a,l=KC[kit]; g='<ellipse cx="34" cy="30" rx="9" ry="5" fill="#fff" opacity=".85" transform="rotate(-32 34 30)"/>'; e=CH
    sh='<ellipse cx="50" cy="88" rx="32" ry="6" fill="#8f0f35" opacity=".35"/>'
    S=[ f'<path d="M24 50L4 32q-3 18 0 36zM76 50L96 32q3 18 0 36z" fill="{l}"/><circle cx="50" cy="50" r="31" fill="{a}"/><path d="M50 19a31 31 0 0 1 22 9L30 74a31 31 0 0 1-9-13L62 21z" fill="{l}" opacity=".6"/>',
        f'<path d="M50 84C10 56 14 22 36 22c8 0 13 6 14 11c1-5 6-11 14-11c22 0 26 34-14 62z" fill="{a}"/>',
        f'<path d="{star(50,52,38,21,5)}" fill="{a}" stroke="{a}" stroke-width="10" stroke-linejoin="round"/>',
        f'<circle cx="50" cy="50" r="33" fill="{a}"/><path d="M50 50m-20 0a20 20 0 1 1 20 20a14 14 0 1 1 0-28" fill="none" stroke="{l}" stroke-width="6" stroke-linecap="round" opacity=".55"/>',
        f'<circle cx="50" cy="51" r="33" fill="#e9b26b"/><path d="M50 20c20 0 33 13 32 30c-1 9-7 7-9 14c-3 8-10 3-16 9c-7 6-13-1-20-1c-9 0-9-7-14-12c-4-5-6-10-5-16c3-15 15-24 32-24z" fill="{a}"/><circle cx="50" cy="51" r="0" fill="#fff"/><path d="M30 38l6 3M64 32l5-4M70 62l5 3M40 68l-3 5" stroke="#fff" stroke-width="3.4" stroke-linecap="round"/>',
        f'<rect x="19" y="24" width="62" height="56" rx="20" fill="{a}"/><path d="M19 58h62v2a20 20 0 0 1-20 20H39a20 20 0 0 1-20-20z" fill="{l}" opacity=".7"/>',
        f'<path d="M16 42a34 22 0 0 1 68 0v4H16z" fill="{a}"/><rect x="13" y="45" width="74" height="12" rx="6" fill="{l}"/><path d="M16 58h68a34 22 0 0 1-68 0z" fill="{a}"/>',
        f'<path d="M50 16c8 14 32 30 32 46a32 22 0 0 1-64 0c0-16 24-32 32-46z" fill="{a}"/><path d="M24 58q26 14 52 0" stroke="{l}" stroke-width="6" fill="none" opacity=".7" stroke-linecap="round"/>',
        f'<circle cx="28" cy="28" r="12" fill="{a}"/><circle cx="72" cy="28" r="12" fill="{a}"/><circle cx="50" cy="50" r="32" fill="{a}"/><circle cx="28" cy="28" r="6" fill="{l}"/><circle cx="72" cy="28" r="6" fill="{l}"/>',
        f'<path d="M20 84V44a30 26 0 0 1 60 0v40l-10-7l-10 7l-10-7l-10 7l-10-7z" fill="{a}"/>' ]
    fy=[50,46,54,50,50,46,71,56,50,48][i]; return sh+S[i]+g+face(50,fy,e,1,'o' if i in(2,8) else 'smile')
F1="'Mochiy Pop One',sans-serif"
b=''
# table cloth
b+=svg(0,0,W,H,'<defs><pattern id="g" width="56" height="56" patternUnits="userSpaceOnUse"><path fill="#ffd0df" d="M0 0h56v56H0z"/><path fill="#ff9dbb" opacity=".6" d="M0 0h28v56H0z"/><path fill="#ff9dbb" opacity=".6" d="M0 0h56v28H0z"/></pattern></defs><path fill="url(#g)" d="M0 0h1200v700H0z"/>')
b+=box(0,0,W,66,f'background:{RED}')
b+=box(28,10,250,46,f"font:400 33px/46px {F1};color:#fff",'Konfekte')
def pill(x,y,w,h,t,bg,fg,fs=15,lab=''): return btn(x,y,w,h,f'background:{bg};color:{fg};border-radius:{h/2}px;font:400 {fs}px/1 {F1};',t,lab)
AR=lambda dr,c:f'<svg width="16" height="16" viewBox="0 0 16 16" aria-hidden="true"><path d="{"M11 2L5 8l6 6" if dr<0 else "M5 2l6 6-6 6"}" fill="none" stroke="{c}" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/></svg>'
b+=pill(392,11,44,44,AR(-1,RED),'#fff',RED,15,'Previous groove')+btn(444,11,312,44,f"background:#fff;border-radius:22px;color:{CH};font:400 18px/1 {F1}",f'Idol Sprint <span style="font:700 14px \'M PLUS Rounded 1c\',sans-serif;margin-left:8px">170 bpm</span>')+pill(764,11,44,44,AR(1,RED),'#fff',RED,15,'Next groove')
b+=pill(930,11,110,44,'Settings','#b80a30','#fff',14)+pill(1050,11,122,44,'Play','#ffe14a',CH,18)
# box
b+=box(24,86,760,392,'background:#9c0c2f;border-radius:30px')+box(24,80,760,390,f'background:{RED};border-radius:30px')
b+=box(38,94,732,362,'background:#fff6f0;border-radius:20px')
for i,(n,k,v) in enumerate(DR):
    x=46+(i%5)*144; y=102+(i//5)*175; a,l=KC[k]
    b+=btn(x,y,140,171,f'background:#ffc6d5;border-radius:16px;box-shadow:inset 0 7px 0 #f3a0b7',f'''{svg(28,8,84,84,candy(i,k),"0 0 100 100")}''',f'{n} from {k}')
    b+=box(x,y+95,140,20,f"font:400 14px/20px {F1};color:{CH};text-align:center",n)
    b+=box(x,y+114,140,18,f"font:700 13px/18px 'M PLUS Rounded 1c',sans-serif;color:#8a1238;text-align:center",k)
    b+=box(x+18,y+144,104,10,'background:#fff6f0;border-radius:5px')+box(x+18,y+144,round(104*v),10,f'background:{RED};border-radius:5px')+box(x+12+round(104*v),y+139,20,20,f'background:#fff;border:5px solid {RED};border-radius:10px')
# lollipop
cx,cy=944,196
b+=svg(804,76,280,290,f'<path d="M140 120L186 300" stroke="#8f0f35" stroke-width="16" opacity=".25" transform="translate(6 6)"/><path d="M140 120L186 300" stroke="#fff" stroke-width="15" stroke-linecap="round"/><circle cx="146" cy="126" r="104" fill="#8f0f35" opacity=".28"/><circle cx="140" cy="120" r="104" fill="#ff4f86"/>'+''.join(f'<path d="M140 120Q{140+70*math.cos(math.radians(t-50)):.0f} {120+70*math.sin(math.radians(t-50)):.0f} {140+104*math.cos(math.radians(t)):.1f} {120+104*math.sin(math.radians(t)):.1f}A104 104 0 0 1 {140+104*math.cos(math.radians(t+30)):.1f} {120+104*math.sin(math.radians(t+30)):.1f}Q{140+70*math.cos(math.radians(t-20)):.0f} {120+70*math.sin(math.radians(t-20)):.0f} 140 120Z" fill="#fff"/>' for t in range(0,360,60))+f'<circle cx="140" cy="120" r="46" fill="#ffe14a"/>')
b+=box(884,166,120,28,f"font:400 20px/28px {F1};color:{CH};text-align:center",'Chaos')+box(884,192,120,32,f"font:400 25px/32px {F1};color:{CH};text-align:center",'60')
b+=pill(1060,112,116,44,'New chaos','#fff',CH,14)
b+=box(1060,176,116,20,f"font:400 14px/20px {F1};color:{CH}",'Break loop')+pill(1060,200,116,44,'Sprinkles',CH,'#fff',14)
b+=pill(1060,264,116,44,'Dice kits','#fff',CH,14)
for i,(n,v) in enumerate(FX):
    x=810+(i%2)*188; y=334+(i//2)*36
    if i==0: b+=box(800,322,384,156,'background:#fff6f0;border-radius:20px')
    b+=box(x,y,82,20,f"font:400 13px/20px {F1};color:{CH}",n)+box(x+84,y+6,86,8,'background:#ffc6d5;border-radius:4px')+box(x+84,y+6,round(86*v),8,f'background:{RED};border-radius:4px')+box(x+76+round(86*v),y+1,18,18,f'background:#fff;border:5px solid {RED};border-radius:9px')
# chocolate bar
b+=box(0,496,W,204,'background:#5b1f22')+box(0,496,W,12,'background:#7a2f2c')
def ct(x,y,w,h,i,k,on): return btn(x,y,w,h,f'background:{"#ffe14a" if on else "#7a2f2c"};border-radius:8px;box-shadow:inset 0 4px 0 {"#fff3a8" if on else "#9a463c"},inset 0 -5px 0 {"#e5b400" if on else "#431315"};color:{CH if on else "#ffe3d6"};font:400 14px/1 {F1}',f'<span style="position:absolute;left:8px;top:10px">{k}</span>'+f'<span style="position:absolute;left:7px;top:34px">{notes(i,42,56,CH if on else "#ffd0b8")}</span>')
b+=tiles(28,548,56,106,3,21,ct,lambda s,x:box(x,518,120,22,f"font:400 15px/22px {F1};color:#fff",s))
b+=box(28,664,1100,22,"font:700 14px/22px 'M PLUS Rounded 1c',sans-serif;color:#ffd0b8",'Click a square to hear it. Drag it into Logic to use it.')
page('Main','Candy box','family=Mochiy+Pop+One&family=M+PLUS+Rounded+1c:wght@700;800',f"background:#ffd0df;font-family:'M PLUS Rounded 1c',sans-serif",b)

# ================= B: the toy
F2="'DotGothic16',monospace"; F2b="'RocknRoll One',sans-serif"; LCD='#c8dc9c'; PX='#1f2f1c'; LIL='#8d6bff'; DK='#2a1470'
b=box(0,0,W,H,'background:#c6ff2e')
b+=svg(0,0,W,H,'<g fill="#a4e600">'+''.join(f'<path d="{star(60+i*155+(j%2)*77,60+j*150,34,15,4,-90)}"/>' for i in range(8) for j in range(5))+'</g>')
b+=box(20,24,1160,664,'background:#4a2bbd;border-radius:86px')+box(20,14,1160,662,f'background:{LIL};border-radius:86px;box-shadow:inset 0 10px 0 #bba6ff,inset 0 -10px 0 #6f4be6')
# circuit seen through plastic
b+=svg(20,14,1160,662,'<g fill="none" stroke="#7a57f2" stroke-width="5"><path d="M60 330H250l40 40V470M1100 330H950l-40 40v90M80 400h120l30 30v60M1080 400H980l-20 20v60"/><circle cx="60" cy="330" r="7"/><circle cx="1100" cy="330" r="7"/><circle cx="80" cy="400" r="7"/><circle cx="1080" cy="400" r="7"/></g>')
b+=box(78,34,260,44,f"font:400 32px/44px {F2b};color:#fff",'Konfekte')
# drum keys left/right
cols=['#ff4fa3','#ff4fa3','#ff4fa3','#ffb800','#ffb800','#00c9c2','#00c9c2','#c6ff2e','#c6ff2e','#ffffff']; dks=['#b01c67']*3+['#b97a00']*2+['#008580']*2+['#82b300']*2+['#b5abd6']
for i,(n,k,v) in enumerate(DR):
    x=62+(i%2)*142; y=94+(i//2)*74
    b+=btn(x,y,134,60,f'background:{cols[i]};border-radius:30px;box-shadow:0 7px 0 {dks[i]},inset 0 5px 0 rgba(255,255,255,.55);color:{DK};text-align:left;padding-left:20px',f'<span style="display:block;font:400 15px/20px {F2b}">{n}</span><span style="display:block;font:400 14px/16px {F2}">{k}</span>')
# LCD
b+=box(356,34,488,428,f'background:{DK};border-radius:34px')+box(374,52,452,392,f'background:{LCD};border-radius:14px;box-shadow:inset 0 6px 0 #a3b87a')
T=lambda x,y,w,t,fs=18,al='left':box(x,y,w,fs+6,f"font:400 {fs}px/{fs+6}px {F2};color:{PX};text-align:{al}",t)
b+=T(392,68,200,'Idol Sprint',24)+T(640,68,168,'170 bpm',24,'right')
# pet, pixel art mirrored
P=["................","..##........##..",".####......####.",".#..#......#..#.",".#..########..#.",".#............#.","#..............#","#...#......#...#","#..###....###..#","#...#......#...#","#......##......#","#..o..#..#..o..#",".#.....##.....#.","..############..","...#..#..#..#...","..##..#..#..##.."]
px=8; g=''.join(f'<rect x="{c*px}" y="{r*px}" width="{px-.6}" height="{px-.6}" opacity="{1 if ch=="#" else .45}"/>' for r,row in enumerate(P) for c,ch in enumerate(row) if ch!='.')
b+=svg(536,104,128,128,f'<g fill="{PX}">{g}</g>')
mn=lambda x,y,s:f'<path d="M{x} {y}h{4*s}v{2*s}h-{3*s}v{7*s}h-{3*s}v-{3*s}h{2*s}z"/>'
b+=svg(392,104,420,130,f'<g fill="{PX}">{mn(60,24,4)}{mn(110,64,3)}{mn(330,60,4)}{mn(300,14,3)}</g>')
b+=T(392,236,210,'Chaos 60: hyper',18)+T(612,236,196,'Loop: Sprinkles',18,'right')
rnd=random.Random(4); G=[ 'X...X...X...X...','....X.......X..o','....X..x....X.x.','xoxoxoxoxoxoxo33','..x...x...x...x.','0..1..3..1..0.3.' ]
g=''
for r,row in enumerate(G):
    for c,ch in enumerate(row): x=c*26; y=r*26; g+=f'<rect x="{x}" y="{y}" width="22" height="22" fill="{PX}" opacity="{ {".":.13,"o":.45}.get(ch,1)}"/>'
b+=svg(394,274,416,156,g+f'<rect x="{26*6-2}" y="-2" width="26" height="160" fill="none" stroke="{PX}" stroke-width="3"/>')
# Chaos dial right
b+=svg(862,36,300,250,f'<circle cx="150" cy="128" r="104" fill="{DK}"/><circle cx="150" cy="120" r="100" fill="#ff4fa3"/><path d="M150 20a100 100 0 0 1 100 100h-14a86 86 0 0 0-86-86z" fill="#ffb3d8"/>'+''.join(f'<rect x="146" y="24" width="8" height="20" rx="4" fill="#b01c67" transform="rotate({t} 150 120)"/>' for t in range(0,360,30))+'<circle cx="150" cy="120" r="66" fill="#ff7fbe"/><circle cx="196" cy="74" r="13" fill="#fff"/>')
b+=box(962,126,100,30,f"font:400 22px/30px {F2b};color:{DK};text-align:center",'Chaos')+box(962,154,100,36,f"font:400 30px/36px {F2};color:{DK};text-align:center",'60')
RB=lambda x,y,w,t,bg='#fff',sh='#b5abd6':btn(x,y,w,44,f"background:{bg};border-radius:22px;box-shadow:0 5px 0 {sh};color:{DK};font:400 14px/1 {F2b}",t)
for i,(n,v) in enumerate(FX):
    x=870+(i%4)*72; y=278+(i//4)*92; a=-135+270*v
    b+=svg(x+8,y,52,56,f'<circle cx="26" cy="30" r="24" fill="{DK}"/><circle cx="26" cy="26" r="24" fill="#fff"/><path d="M26 26V8" stroke="#ff4fa3" stroke-width="6" stroke-linecap="round" transform="rotate({a:.0f} 26 26)"/>')+box(x-4,y+56,76,20,f"font:400 13px/20px {F2b};color:#fff;text-align:center",n)
b+=RB(374,474,82,'Dice')+RB(464,474,110,'New chaos')+RB(582,474,104,'Loop')+RB(694,474,132,'Play','#c6ff2e','#82b300')
b+=RB(1018,474,112,'Settings')
def lt(x,y,w,h,i,k,on): return btn(x,y,w,h,f'background:{PX if on else LCD};border-radius:8px;box-shadow:0 0 0 4px {DK};color:{LCD if on else PX};font:400 16px/1 {F2}',f'<span style="position:absolute;left:7px;top:6px">{k}</span><span style="position:absolute;left:6px;top:26px">{notes(i,38,42,LCD if on else PX)}</span>')
b+=tiles(76,564,50,74,9,24,lt,lambda s,x:box(x,534,110,22,f"font:400 14px/22px {F2b};color:#fff",s))
page('Toy','Toy handheld','family=DotGothic16&family=RocknRoll+One',f"background:#c6ff2e;font-family:'RocknRoll One',sans-serif",b)

# ================= C: idol magazine
F3="'Dela Gothic One',sans-serif"; F3b="'Zen Maru Gothic',sans-serif"; INK='#190a3d'; PK='#ff1f8f'; CY='#19c8ff'; YE='#ffe600'
out=lambda c,w:f'-webkit-text-stroke:{w}px {c};paint-order:stroke fill'
b=svg(0,0,W,H,f'<defs><pattern id="h" width="14" height="14" patternUnits="userSpaceOnUse"><circle cx="7" cy="7" r="3.4" fill="#ffc400"/></pattern></defs><path fill="{YE}" d="M0 0h1200v700H0z"/><path fill="url(#h)" d="M0 0h1200v700H0z"/>'+''.join(f'<path d="M930 232L{930+900*math.cos(math.radians(t)):.0f} {232+900*math.sin(math.radians(t)):.0f}L{930+900*math.cos(math.radians(t+9)):.0f} {232+900*math.sin(math.radians(t+9)):.0f}Z" fill="#fff"/>' for t in range(0,360,18))+f'<path d="M0 0H1200V52L0 84Z" fill="{PK}"/><path d="M0 506L1200 480V700H0Z" fill="{CY}"/>')
b+=box(22,4,330,72,f"font:400 44px/72px {F3};color:{YE};{out(INK,9)};transform:rotate(-3deg);transform-origin:0 50%",'Konfekte')
SB=lambda x,y,w,h,t,bg,fg,fs=15,r=0:btn(x,y,w,h,f"background:{bg};color:{fg};border:4px solid #fff;border-radius:14px;box-shadow:0 0 0 3px {INK};font:400 {fs}px/1 {F3};transform:rotate({r}deg)",t)
b+=btn(388,12,44,44,f'background:#fff;border-radius:22px;box-shadow:0 0 0 3px {INK}',AR(-1,INK),'Previous groove')+SB(444,10,300,48,'Idol Sprint&nbsp; 170 bpm','#fff',INK,17)+btn(756,12,44,44,f'background:#fff;border-radius:22px;box-shadow:0 0 0 3px {INK}',AR(1,INK),'Next groove')
b+=SB(938,10,104,48,'Settings','#fff',INK,14)+SB(1056,8,122,52,'Play',CY,INK,20,2)
# matrix
b+=box(24,94,712,394,f'background:#fff;border-radius:22px;box-shadow:0 0 0 4px {INK}')
KX=[('#ff8ac4'),('#a56bff'),('#ff5a1f'),(PK),('#1f8bff'),('#ff3b5c'),('#00c7a8'),('#ffc400')]
for j,k in enumerate(KITS): b+=btn(236+j*61,100,60,34,f"font:400 12px/14px {F3};color:{INK};text-align:center",k)
SH=['M20 33C2 20 6 7 14 7c4 0 6 3 6 5c0-2 2-5 6-5c8 0 12 13-6 26z',star(20,20,17,8.5,5),star(20,20,17,10,8),'M20 5a15 15 0 1 0 .1 0z',star(20,20,18,7,4),'M9 7h22a5 5 0 0 1 5 5v16a5 5 0 0 1-5 5H9a5 5 0 0 1-5-5V12a5 5 0 0 1 5-5z',star(20,20,17,13,6),'M20 5c4 8 14 13 14 20a14 10 0 0 1-28 0c0-7 10-12 14-20z']
for i,(n,k,v) in enumerate(DR):
    y=136+i*34
    if i%2==0: b+=box(32,y,696,34,'background:#fff0f7;border-radius:10px')
    b+=box(44,y,110,34,f"font:400 14px/34px {F3};color:{INK}",n)+box(156,y+14,68,6,f'background:{INK};border-radius:3px')+box(156+round(56*v),y+8,14,18,f'background:{PK};border-radius:5px;box-shadow:0 0 0 2px {INK}')
    s=''
    for j,kk in enumerate(KITS):
        on=kk==k; s+=f'<g transform="translate({j*61+10} {-3 if on else 0})">'+(f'<path d="{SH[j]}" fill="{KX[j]}" stroke="{INK}" stroke-width="3" stroke-linejoin="round"/>' if on else f'<circle cx="20" cy="18" r="5" fill="#d9c9e8"/>')+'</g>'
    b+=svg(236,y-1,490,38,s)
# chaos face
b+=svg(758,72,344,330,f'<path d="{star(172,162,160,128,16)}" fill="{INK}" transform="translate(7 7)"/><path d="{star(172,162,160,128,16)}" fill="{PK}" stroke="#fff" stroke-width="8"/><circle cx="172" cy="162" r="98" fill="#fff" stroke="{INK}" stroke-width="6"/><path d="M172 162m-98 0a98 98 0 0 1 72-94" fill="none" stroke="{CY}" stroke-width="14"/><path d="M106 235A98 98 0 1 1 262 122" fill="none" stroke="{CY}" stroke-width="16"/>'+''.join(f'<path d="M{x} 138m0 0a4 4 0 0 1 8 0a9 9 0 0 1-18 0a14 14 0 0 1 28 0a19 19 0 0 1-36 6" fill="none" stroke="{INK}" stroke-width="5" stroke-linecap="round"/>' for x in (131,206))+f'<path d="M138 180h70a35 34 0 0 1-70 0z" fill="{INK}"/><path d="M152 206a22 14 0 0 1 42 0a35 34 0 0 1-42 0z" fill="{PK}"/><circle cx="262" cy="122" r="15" fill="{YE}" stroke="{INK}" stroke-width="5"/>')
b+=box(800,334,260,62,f"font:400 40px/62px {F3};color:{YE};{out(INK,10)};text-align:center;transform:rotate(-4deg)",'Chaos 60')
b+=SB(1064,94,114,46,'New chaos','#fff',INK,13,3)+SB(1064,158,114,46,'Sprinkles',YE,INK,13,-2)+SB(1064,222,114,46,'Dice kits','#fff',INK,13,2)
b+=box(754,404,424,86,f'background:#fff;border-radius:18px;box-shadow:0 0 0 4px {INK}')
for i,(n,v) in enumerate(FX):
    x=766+(i%4)*103; y=408+(i//4)*40
    b+=box(x,y,96,20,f"font:400 12px/20px {F3};color:{INK}",n)+box(x,y+24,90,6,f'background:{INK};border-radius:3px')+box(x+round(76*v),y+18,14,18,f'background:{CY};border-radius:5px;box-shadow:0 0 0 2px {INK}')
def mt(x,y,w,h,i,k,on): return btn(x,y-(6 if on else 0),w,h,f'background:{YE if on else "#fff"};border-radius:10px;box-shadow:0 0 0 3px {INK},5px 6px 0 3px {INK};color:{INK};font:400 15px/1 {F3}',f'<span style="position:absolute;left:8px;top:8px">{k}</span><span style="position:absolute;left:6px;top:32px">{notes(i,42,58,PK)}</span>')
b+=tiles(28,556,54,100,6,20,mt,lambda s,x:box(x,520,120,26,f"font:400 18px/26px {F3};color:#fff;{out(INK,6)}",s))
b+=box(28,668,1100,24,f"font:900 14px/24px {F3b};color:{INK}",'Click a card to hear it. Drag it into Logic to use it.')
page('Magazine','Idol magazine','family=Dela+Gothic+One&family=Zen+Maru+Gothic:wght@900',f"background:{YE};font-family:'Dela Gothic One',sans-serif",b)
names=[('Main','1 Candy box'),('Toy','2 Toy handheld'),('Magazine','3 Idol magazine')]
json.dump({"v":3,"createdOnFiles":{"v":1,"at":"2026-12-30T07:20:00Z"},"title":"Konfekte window designs","launch":{"view":"canvas"},"pages":[],"boards":{f'{n}.dc.html':{"x":0,"y":i*820,"w":W,"h":H,"title":t} for i,(n,t) in enumerate(names)},"order":[f'{n}.dc.html' for n,_ in names],"notes":{},"designSystems":[]},open('project/canvas.json','w'))
