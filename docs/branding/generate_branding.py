#!/usr/bin/env python3
"""Atlas Orbital UE5 branding: semi-transparent mesh terrain + mesh rover.
Procedural, reproducible. Palette: navy #050E24, cyan #00D9FF, white/silver.
Thin elegant mesh (like approved wire-sphere splash), fog-of-war reveal motif:
black unscanned -> cyan mesh revealed at a glowing scan edge."""
import math, random, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter

OUT = os.path.dirname(os.path.abspath(__file__))
NAVY=(5,14,36); CYAN=(0,217,255); WHITE=(240,248,255); SILVER=(170,190,210)
BOLD="/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf"
MED="/usr/share/fonts/truetype/noto/NotoSans-Medium.ttf"
LIGHT="/usr/share/fonts/truetype/dejavu/DejaVuSans-ExtraLight.ttf"
REG="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
SS=2  # supersample

def font(p,s): return ImageFont.truetype(p,int(s*SS))
def lerp(a,b,t): return tuple(int(a[i]+(b[i]-a[i])*t) for i in range(3))
def smooth(t): t=max(0,min(1,t)); return t*t*(3-2*t)

def height(x,z):
    h=0.55*math.sin(x*3.1+1.2)*math.cos(z*4.0-0.6)
    h+=0.35*math.sin(x*6.3-z*5.0)
    h+=0.8*math.exp(-((x+0.45)**2+(z-0.35)**2)*6)          # hill left
    h+=0.65*math.exp(-((x-0.75)**2+(z-0.25)**2)*7)          # hill right
    d=math.sqrt((x-0.15)**2+((z-0.55)*1.6)**2)
    h+=0.55*math.exp(-((d-0.34)**2)*55)-0.35*math.exp(-d*d*18)  # crater rim+bowl
    h+=0.25*math.exp(-((x+0.1)**2)*3)*math.sin(z*9)
    return h

def bg(W,H,transparent=False):
    if transparent: return Image.new("RGBA",(W*SS,H*SS),(0,0,0,0))
    img=Image.new("RGBA",(W*SS,H*SS),NAVY+(255,))
    d=ImageDraw.Draw(img)
    for y in range(H*SS):
        t=y/(H*SS)
        d.line([(0,y),(W*SS,y)],fill=lerp((3,7,20),(8,22,52),t)+(255,))
    rnd=random.Random(7)
    for _ in range(int(W*H/2600)):
        x,y=rnd.random()*W*SS,rnd.random()*H*0.62*SS; r=rnd.choice([1,1,1,2])
        a=rnd.randint(40,170)
        d.ellipse([x-r,y-r,x+r,y+r],fill=WHITE+(a,))
    return img

def terrain(img,W,H,horizon,edge_x,rover_xy=None):
    """Mesh terrain; reveal alpha ramps across diagonal scan edge (black left)."""
    ov=Image.new("RGBA",img.size,(0,0,0,0)); d=ImageDraw.Draw(ov)
    NX,NZ=56,30; pts={}
    for j in range(NZ+1):
        z=j/NZ
        for i in range(NX+1):
            x=-1.25+2.5*i/NX
            sx=W/2 + x*W*(0.42+0.62*z)
            sy=horizon+(H-horizon)*(z**1.55) - height(x,z)*H*0.085*(0.35+0.85*z)
            pts[(i,j)]=(sx*SS,sy*SS,x,z,sx,sy)
    def alpha(sx,sy):
        e=edge_x+(sy-horizon)*0.35   # diagonal edge
        a=smooth((sx-e)/(W*0.16))
        if rover_xy:
            dist=math.hypot(sx-rover_xy[0],(sy-rover_xy[1])*1.8)
            a=max(a,smooth(1-dist/(W*0.30)))
        return a
    # translucent revealed fill
    for j in range(NZ):
        for i in range(NX):
            quad=[pts[(i,j)][:2],pts[(i+1,j)][:2],pts[(i+1,j+1)][:2],pts[(i,j+1)][:2]]
            cx=sum(p[0] for p in quad)/4/SS; cy=sum(p[1] for p in quad)/4/SS
            a=alpha(cx,cy)
            if a>0.03:
                h=height(pts[(i,j)][2],pts[(i,j)][3])
                col=lerp((4,30,58),(0,90,130),max(0,min(1,0.5+h*0.45)))
                d.polygon(quad,fill=col+(int(95*a),))
    # mesh lines, segment alpha
    for j in range(NZ+1):
        for i in range(NX):
            p,q=pts[(i,j)],pts[(i+1,j)]
            a=alpha((p[4]+q[4])/2,(p[5]+q[5])/2)
            if a<0.02: continue
            h=height(p[2],p[3]); col=lerp(CYAN,WHITE,max(0,min(1,0.25+h*0.5)))
            d.line([p[:2],q[:2]],fill=col+(int(215*a),),width=SS)
    for i in range(NX+1):
        for j in range(NZ):
            p,q=pts[(i,j)],pts[(i,j+1)]
            a=alpha((p[4]+q[4])/2,(p[5]+q[5])/2)
            if a<0.02: continue
            d.line([p[:2],q[:2]],fill=CYAN+(int(150*a),),width=SS)
    # glowing scan edge
    edge=[]
    for k in range(41):
        sy=horizon+(H-horizon)*k/40
        edge.append(((edge_x+(sy-horizon)*0.35)*SS,sy*SS))
    glow=Image.new("RGBA",img.size,(0,0,0,0)); gd=ImageDraw.Draw(glow)
    gd.line(edge,fill=CYAN+(160,),width=5*SS)
    img.alpha_composite(glow.filter(ImageFilter.GaussianBlur(6*SS)))
    d.line(edge,fill=WHITE+(200,),width=SS)
    img.alpha_composite(ov)
    return pts

def pin(img,x,y,s=1.0,alpha=255):
    d=ImageDraw.Draw(img); x,y=x*SS,y*SS; s*=SS
    d.line([(x,y),(x,y-26*s)],fill=CYAN+(alpha,),width=max(1,int(1.4*s)))
    d.polygon([(x,y-38*s),(x+8*s,y-26*s),(x,y-14*s),(x-8*s,y-26*s)],outline=WHITE+(alpha,),fill=CYAN+(int(alpha*0.35),))
    d.ellipse([x-2.5*s,y-28.5*s,x+2.5*s,y-23.5*s],fill=WHITE+(alpha,))

def rover(img,cx,cy,s):
    """Semi-transparent wire-mesh rover, 3/4 side view facing right. cy=ground under wheels."""
    ov=Image.new("RGBA",img.size,(0,0,0,0)); d=ImageDraw.Draw(ov)
    def P(x,y): return ((cx+x*s)*SS,(cy+y*s)*SS)
    def line(pts,col=WHITE,a=225,w=1.6):
        d.line([P(*p) for p in pts],fill=col+(a,),width=max(1,int(w*s*SS)),joint="curve")
    def poly(pts,fill_a=34,col=CYAN,edge_a=220,w=1.6):
        d.polygon([P(*p) for p in pts],fill=col+(fill_a,))
        line(pts+[pts[0]],WHITE,edge_a,w)
    # ground scan ellipse (dashed)
    for k in range(72):
        if k%2: continue
        a1,a2=k/72*2*math.pi,(k+1)/72*2*math.pi
        line([(150*math.cos(a1),14+30*math.sin(a1)),(150*math.cos(a2),14+30*math.sin(a2))],CYAN,150,1.3)
    dx,dy=30,-20  # depth offset
    wheels=[(-88,0),(2,4),(88,0)]
    # far-side wheels + legs (fainter)
    for wx,wy in wheels:
        fx,fy=wx+dx,wy+dy-6
        d.ellipse([P(fx-27,fy-27),P(fx+27,fy+27)],outline=SILVER+(110,),width=max(1,int(1.4*s*SS)))
        line([(wx*0.55,-78),(fx,fy)],SILVER,110,1.4)
    # rocker-bogie arms
    line([(-30,-86),(-88,0)],WHITE,220,2); line([(-30,-86),(2,4)],WHITE,220,2)
    line([(38,-86),(88,0)],WHITE,220,2); line([(38,-86),(2,4)],SILVER,160,1.5)
    line([(-30,-86),(38,-86)],WHITE,200,1.8)
    # RTG rear (angled finned cylinder)
    poly([(-104,-96),(-138,-128),(-122,-142),(-88,-110)],42)
    for t in range(5):
        x1=-104-7*t; line([(x1,-96-7*t),(x1+16,-110-7*t)],CYAN,170,1.2)
    # body box: side, top, front faces translucent
    poly([(-102,-148),(78,-148),(78,-84),(-102,-84)],30)                       # side
    poly([(-102,-148),(-102+dx,-148+dy),(78+dx,-148+dy),(78,-148)],52)          # top
    poly([(78,-148),(78+dx,-148+dy),(78+dx,-84+dy),(78,-84)],44)                # front
    # deck panel mesh
    for gx in range(-80,70,25): line([(gx,-148),(gx+dx,-148+dy)],CYAN,120,1)
    for gy in (-132,-116,-100): line([(-102,gy),(78,gy)],CYAN,95,1)
    for gx in range(-75,76,25): line([(gx,-148),(gx,-84)],CYAN,80,1)
    # deck details: antenna dish + UHF stick + sample tubes
    d.ellipse([P(-72,-176),P(-28,-156)],outline=WHITE+(220,),width=max(1,int(1.6*s*SS)),fill=CYAN+(30,))
    line([(-50,-166),(-50,-148)],WHITE,200,1.4); line([(-50,-166),(-38,-182)],CYAN,200,1.2)
    line([(8,-148),(8,-188)],WHITE,210,1.4); d.ellipse([P(3,-196),P(13,-186)],outline=CYAN+(230,),width=max(1,int(1.4*s*SS)))
    for tx in (28,42,56):
        d.ellipse([P(tx,-158),P(tx+10,-148)],outline=SILVER+(190,),width=max(1,int(1.2*s*SS)))
    # mast + camera head (two eyes)
    line([(58,-148),(58,-214)],WHITE,235,2.2); line([(66,-148),(66,-214)],SILVER,150,1.3)
    poly([(34,-248),(88,-248),(88,-214),(34,-214)],46)
    for ex in (50,72):
        d.ellipse([P(ex-8,-240),P(ex+8,-224)],outline=CYAN+(255,),width=max(1,int(1.8*s*SS)),fill=WHITE+(70,))
        d.ellipse([P(ex-2.5,-234.5),P(ex+2.5,-229.5)],fill=WHITE+(255,))
    line([(61,-248),(61,-262)],CYAN,220,1.4)
    d.ellipse([P(57,-268),P(65,-260)],fill=CYAN+(255,))
    # robotic arm front, reaching down-right
    line([(78,-104),(118,-78),(142,-118),(158,-84)],WHITE,235,2.2)
    for jx,jy in [(78,-104),(118,-78),(142,-118)]:
        d.ellipse([P(jx-6,jy-6),P(jx+6,jy+6)],outline=CYAN+(255,),width=max(1,int(1.6*s*SS)),fill=CYAN+(45,))
    line([(158,-84),(170,-70)],CYAN,240,2); line([(158,-84),(150,-66)],CYAN,240,2)
    # near wheels: mesh circles, spokes, tread
    for wx,wy in wheels:
        r=30
        d.ellipse([P(wx-r,wy-r),P(wx+r,wy+r)],outline=WHITE+(245,),width=max(1,int(2*s*SS)),fill=CYAN+(26,))
        d.ellipse([P(wx-r*0.62,wy-r*0.62),P(wx+r*0.62,wy+r*0.62)],outline=CYAN+(190,),width=max(1,int(1.3*s*SS)))
        for k in range(8):
            a=k/8*2*math.pi
            line([(wx,wy),(wx+r*math.cos(a),wy+r*math.sin(a))],CYAN,150,1.1)
        for k in range(16):
            a=k/16*2*math.pi
            line([(wx+r*math.cos(a),wy+r*math.sin(a)),(wx+(r+5)*math.cos(a),wy+(r+5)*math.sin(a))],WHITE,200,1.2)
        d.ellipse([P(wx-6,wy-6),P(wx+6,wy+6)],outline=WHITE+(255,),width=max(1,int(1.6*s*SS)),fill=CYAN+(90,))
    img.alpha_composite(ov)

def orbit(img,W,H,sat_xy,beam_to=None):
    ov=Image.new("RGBA",img.size,(0,0,0,0)); d=ImageDraw.Draw(ov)
    # orbital ring arc
    bbox=[(-W*0.15*SS,-H*0.55*SS),(W*1.15*SS,H*0.75*SS)]
    d.arc(bbox,start=195,end=345,fill=CYAN+(110,),width=SS)
    d.arc(bbox,start=205,end=335,fill=WHITE+(55,),width=SS)
    sx,sy=sat_xy
    if beam_to:
        bx,by=beam_to
        d.polygon([(sx*SS,sy*SS),((bx-120)*SS,(by+10)*SS),((bx+150)*SS,(by+10)*SS)],fill=CYAN+(26,))
        d.line([(sx*SS,sy*SS),((bx-120)*SS,(by+10)*SS)],fill=CYAN+(90,),width=SS)
        d.line([(sx*SS,sy*SS),((bx+150)*SS,(by+10)*SS)],fill=CYAN+(90,),width=SS)
    # satellite wireframe: bus + solar panels
    def R(x1,y1,x2,y2,a=230):
        d.rectangle([x1*SS,y1*SS,x2*SS,y2*SS],outline=WHITE+(a,),fill=CYAN+(38,),width=max(1,SS))
    R(sx-16,sy-12,sx+16,sy+12); R(sx-78,sy-9,sx-22,sy+9,200); R(sx+22,sy-9,sx+78,sy+9,200)
    for gx in range(-70,71,14):
        if abs(gx)>20: d.line([((sx+gx)*SS,(sy-9)*SS),((sx+gx)*SS,(sy+9)*SS)],fill=CYAN+(130,),width=SS)
    d.line([(sx*SS,(sy+12)*SS),(sx*SS,(sy+26)*SS)],fill=WHITE+(220,),width=SS)
    d.ellipse([(sx-5)*SS,(sy+24)*SS,(sx+5)*SS,(sy+34)*SS],outline=CYAN+(255,),width=SS)
    img.alpha_composite(ov)

def tracked(d,x,y,text,f,fill,track=0):
    for ch in text:
        d.text((x,y),ch,font=f,fill=fill)
        x+=d.textlength(ch,font=f)+track*SS
    return x

def text_w(d,text,f,track=0):
    return sum(d.textlength(c,font=f) for c in text)+track*SS*max(0,len(text)-1)

def save(img,name,W,H):
    img.resize((W,H),Image.LANCZOS).save(os.path.join(OUT,name))
    print(name,W,H)

def banner(W,H,name,title_size,sub_size):
    img=bg(W,H)
    rover_xy=(W*0.70,H*0.80)
    terrain(img,W,H,horizon=H*0.60,edge_x=W*0.40,rover_xy=rover_xy)
    orbit(img,W,H,(W*0.78,H*0.16),beam_to=rover_xy)
    pin(img,W*0.90,H*0.66,0.9); pin(img,W*0.58,H*0.60,0.65,190)
    rover(img,rover_xy[0],rover_xy[1],s=H/640*1.05)
    # readability scrim behind text, fading right
    scrim=Image.new("RGBA",img.size,(0,0,0,0)); sd=ImageDraw.Draw(scrim)
    for xx in range(int(W*0.62*SS)):
        a=int(150*(1-xx/(W*0.62*SS))**1.5)
        sd.line([(xx,0),(xx,H*SS)],fill=(3,7,20,a))
    img.alpha_composite(scrim)
    d=ImageDraw.Draw(img)
    x=W*0.055*SS; y=H*0.13*SS
    tracked(d,x,y,"ATLAS",font(BOLD,title_size),WHITE+(255,),track=title_size*0.06)
    y+=title_size*1.18*SS
    tracked(d,x,y,"ORBITAL",font(BOLD,title_size),CYAN+(255,),track=title_size*0.06)
    y+=title_size*1.35*SS
    d.line([(x,y),(x+W*0.30*SS,y)],fill=CYAN+(255,),width=3*SS)
    y+=H*0.045*SS
    tracked(d,x,y,"UNREAL ENGINE 5  ·  ORBITAL SCANNING",font(MED,sub_size),SILVER+(255,),track=sub_size*0.22)
    y+=sub_size*2.1*SS
    d.text((x,y),"Exploring beyond. Scanning what's next.",font=font(LIGHT,sub_size*1.25),fill=WHITE+(235,))
    save(img,name,W,H)

def logo(name,transparent=False):
    W=H=1024
    img=bg(W,H,transparent)
    if not transparent:
        d=ImageDraw.Draw(img)
        d.rounded_rectangle([18*SS,18*SS,(W-18)*SS,(H-18)*SS],radius=90*SS,outline=CYAN+(140,),width=2*SS)
    rover_xy=(W*0.50,H*0.72)
    terrain(img,W,H,horizon=H*0.56,edge_x=W*0.08,rover_xy=rover_xy)
    orbit(img,W,H,(W*0.66,H*0.17),beam_to=rover_xy)
    pin(img,W*0.82,H*0.62,1.0)
    rover(img,rover_xy[0],rover_xy[1],s=1.72)
    save(img,name,W,H)

def board():
    W,H=1600,1100
    img=bg(W,H); d=ImageDraw.Draw(img)
    tracked(d,70*SS,55*SS,"ATLAS ORBITAL — UE5",font(BOLD,52),WHITE+(255,),track=4)
    d.text((70*SS,130*SS),"Mesh terrain · mesh rover · semi-transparent scan reveal",
           font=font(LIGHT,30),fill=SILVER+(255,))
    # logo panel
    panel=Image.open(os.path.join(OUT,"logo.png")).resize((430*SS,430*SS),Image.LANCZOS)
    img.alpha_composite(panel,(70*SS,210*SS))
    d.text((70*SS,660*SS),"Primary icon — mesh rover on mesh terrain",font=font(MED,24),fill=WHITE+(255,))
    # palette
    sw=[("Deep Space Navy","#050E24",NAVY),("Signal Cyan","#00D9FF",CYAN),
        ("Scan White","#F0F8FF",WHITE),("Orbital Silver","#AABED2",SILVER),("Fog Black","#000000",(0,0,0))]
    x=580
    d.text((x*SS,210*SS),"PALETTE",font=font(BOLD,26),fill=CYAN+(255,))
    for i,(n,hx,col) in enumerate(sw):
        yy=255+i*86
        d.rounded_rectangle([x*SS,yy*SS,(x+110)*SS,(yy+64)*SS],radius=12*SS,
                            fill=col+(255,),outline=CYAN+(160,),width=SS)
        d.text(((x+135)*SS,(yy+4)*SS),n,font=font(MED,26),fill=WHITE+(255,))
        d.text(((x+135)*SS,(yy+36)*SS),hx,font=font(REG,22),fill=SILVER+(255,))
    # type + rules
    x2=1120
    d.text((x2*SS,210*SS),"TYPE",font=font(BOLD,26),fill=CYAN+(255,))
    d.text((x2*SS,255*SS),"ATLAS",font=font(BOLD,58),fill=WHITE+(255,))
    d.text((x2*SS,325*SS),"ORBITAL",font=font(BOLD,58),fill=CYAN+(255,))
    d.text((x2*SS,405*SS),"Wide tracking, caps.\nLight tagline, sentence case.",font=font(LIGHT,24),fill=SILVER+(255,))
    rules=["Thin mesh only — never thick, never solid cartoon.",
           "Rover + terrain semi-transparent, cyan/white on navy.",
           "Black fog left, revealed mesh right, glowing scan edge.",
           "Pins appear only inside revealed ground.",
           "Orbital ring + beam = late-game orbital scanning."]
    d.text((70*SS,730*SS),"MOTIF RULES",font=font(BOLD,26),fill=CYAN+(255,))
    for i,r in enumerate(rules):
        d.text((70*SS,(775+i*44)*SS),"—  "+r,font=font(REG,26),fill=WHITE+(235,))
    save(img,"brand-board.png",W,H)

def svg_logo():
    """Crisp SVG master: same motif, simplified mesh."""
    W,H=1024,1024; NX,NZ=36,18; horizon=620
    lines=[]
    pts={}
    for j in range(NZ+1):
        z=j/NZ
        for i in range(NX+1):
            x=-1.25+2.5*i/NX
            sx=W/2+x*W*(0.42+0.62*z)
            sy=horizon+(H-horizon)*(z**1.55)-height(x,z)*H*0.085*(0.35+0.85*z)
            pts[(i,j)]=(sx,sy)
    def op(sx): return round(smooth((sx-170)/180),2)
    for j in range(NZ+1):
        for i in range(NX):
            p,q=pts[(i,j)],pts[(i+1,j)]; o=op((p[0]+q[0])/2)
            if o>0.02: lines.append(f'<line x1="{p[0]:.0f}" y1="{p[1]:.0f}" x2="{q[0]:.0f}" y2="{q[1]:.0f}" stroke="#00D9FF" stroke-opacity="{o*0.85:.2f}"/>')
    for i in range(NX+1):
        for j in range(NZ):
            p,q=pts[(i,j)],pts[(i,j+1)]; o=op((p[0]+q[0])/2)
            if o>0.02: lines.append(f'<line x1="{p[0]:.0f}" y1="{p[1]:.0f}" x2="{q[0]:.0f}" y2="{q[1]:.0f}" stroke="#00D9FF" stroke-opacity="{o*0.55:.2f}"/>')
    # rover simplified wireframe, centre (512,758) scale 1.55
    cx,cy,s=512,758,1.55
    def P(x,y): return f"{cx+x*s:.0f},{cy+y*s:.0f}"
    def poly(pts_,fill=0.14):
        return f'<polygon points="{" ".join(P(*p) for p in pts_)}" fill="#00D9FF" fill-opacity="{fill}" stroke="#F0F8FF" stroke-width="2.5"/>'
    def ln(pts_,col="#F0F8FF",w=2.5):
        return f'<polyline points="{" ".join(P(*p) for p in pts_)}" fill="none" stroke="{col}" stroke-width="{w}"/>'
    r=[poly([(-102,-148),(78,-148),(78,-84),(-102,-84)]),
       poly([(-102,-148),(-72,-168),(108,-168),(78,-148)],0.22),
       poly([(78,-148),(108,-168),(108,-104),(78,-84)],0.18),
       poly([(34,-248),(88,-248),(88,-214),(34,-214)],0.2),
       ln([(58,-148),(58,-214)]),ln([(78,-104),(118,-78),(142,-118),(158,-84)]),
       ln([(-30,-86),(-88,0)]),ln([(-30,-86),(2,4)]),ln([(38,-86),(88,0)]),
       poly([(-104,-96),(-138,-128),(-122,-142),(-88,-110)],0.18)]
    for ex in (50,72):
        r.append(f'<circle cx="{cx+ex*s:.0f}" cy="{cy-232*s:.0f}" r="{8*s:.0f}" fill="#F0F8FF" fill-opacity="0.3" stroke="#00D9FF" stroke-width="2.5"/>')
    for wx,wy in [(-88,0),(2,4),(88,0)]:
        r.append(f'<circle cx="{cx+wx*s:.0f}" cy="{cy+wy*s:.0f}" r="{30*s:.0f}" fill="#00D9FF" fill-opacity="0.1" stroke="#F0F8FF" stroke-width="3"/>')
        r.append(f'<circle cx="{cx+wx*s:.0f}" cy="{cy+wy*s:.0f}" r="{18*s:.0f}" fill="none" stroke="#00D9FF" stroke-width="2"/>')
        for k in range(8):
            a=k/8*2*math.pi
            r.append(ln([(wx,wy),(wx+30*math.cos(a),wy+30*math.sin(a))],"#00D9FF",1.6))
    svg=f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1024 1024">
<rect width="1024" height="1024" fill="#050E24"/>
<ellipse cx="512" cy="180" rx="620" ry="300" fill="none" stroke="#00D9FF" stroke-opacity="0.45"/>
<polygon points="676,190 392,768 662,768" fill="#00D9FF" fill-opacity="0.1"/>
{chr(10).join(lines)}
{chr(10).join(r)}
</svg>'''
    open(os.path.join(OUT,"logo.svg"),"w").write(svg); print("logo.svg")

if __name__=="__main__":
    logo("logo.png"); logo("logo-transparent.png",transparent=True); svg_logo()
    banner(1600,640,"banner.png",92,25)
    banner(1280,640,"social-banner.png",76,21)
    board()
