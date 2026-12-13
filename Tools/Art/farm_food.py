"""농장 조리 효과와 발사체의 단면, 유선, 표면 무늬를 함께 굽는다. 인자는 OBJ와 재질 원본을 둘 폴더다."""
from pathlib import Path
import sys

import numpy as np
from PIL import Image

out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
tau = 2 * np.pi
sin, cos = np.sin, np.cos


def bake(name, shape, colors, steps, sides):
    # 단면별 폐곡선을 이은 표면이다. UV 이음새는 중복 정점을 쓰고 끝단은 작은 폭으로 좁힌다.
    a, t = np.meshgrid(np.linspace(0, tau, sides+1), np.linspace(.001, .999, steps+1))
    xyz = np.stack(np.broadcast_arrays(*shape(a, t)), axis=-1)
    with (out / f'SM_{name}.obj').open('w', encoding='ascii') as f:
        print('o SM_'+name, 's 1', sep='\n', file=f)
        for (x, y, z), u, v in zip(xyz.reshape(-1, 3), a.flat, t.flat):
            print(f'v {x:.5f} {y:.5f} {z:.5f}\nvt {u/tau:.6f} {1-v:.6f}', file=f)
        for i in range(steps):
            for j in range(sides):
                n = 1+i*(sides+1)+j
                for k, l, m in [(n, n+1, n+sides+2), (n, n+sides+2, n+sides+1)]:
                    print(f'f {k}/{k} {l}/{l} {m}/{m}', file=f)
    a, t = np.meshgrid(np.linspace(0, tau, 512), np.linspace(0, 1, 512))
    rgb = colors(a, t)
    Image.fromarray(np.clip(rgb, 0, 255).astype('uint8')).save(out / f'T_{name}.png')


def paint(palette, value):
    stops = np.linspace(0, 1, len(palette))
    return np.stack([np.interp(value, stops, channel) for channel in zip(*palette)], axis=-1)


def pool(name):
    honey = name == 'WildHoney'
    mash = name == 'WhippedMash'
    rng = np.random.default_rng(17)
    def shape(a, t):
        r = (1-t) ** .63
        rim = 86+6*cos(a*5+.2)+5*sin(7*a)+4*cos(11*a+.5)+3*sin(18*a)
        if honey:
            rim += 6*sin(a*4-.6)+2*cos(15*a)
        swirl = a*3+11*r
        z = (1-np.exp(-40*t))*(5+5*t+1.2*cos(a*6)*r+.9*sin(swirl)*r)
        if mash:
            z += 19*t+5*np.sqrt(t*r)*(1+sin(swirl*2))+2*r*sin(a*12)
        elif honey:
            z += (1-np.exp(-40*t))*(3*cos(r*15+sin(3*a)*r)+4*r*r)
        else:
            z += 1.3*sin(24*r)*r
        return r*rim*cos(a), r*rim*sin(a), z
    def colors(a, t):
        x,y,z = shape(a,t)
        r = (1-t)**.63
        if honey:
            h = .49+.07*sin(4*a+14*r)+.09*cos(20*r+sin(4*a))+.18*cos(a-2)*r
            h += .29*np.exp(-((t-.11)/.03)**2) + .12*cos(30*r)
            h -= .6*np.exp(-t*25)
            rgb = paint([(147,48,0),(229,93,0),(255,160,0),(255,206,23),(255,246,143)],h)
            for j in range(28):
                u,v=rng.uniform(-63,63,2)
                size=rng.uniform(1.8,7)
                q=np.hypot(x-u,y-v)/size
                rgb[(q<1)&(q>.79)]=(234,111,2)
                rgb[(q<.81)&((y-v)>.35*size)]=(255,248,146)
            rgb[(abs(t-.085-.015*sin(a*9))<.019)&(sin(6*a)>.22)]=(255,253,200)
            rgb[(abs(t-.35-.045*cos(a*3))<.013)&(sin(5*a)>.66)]=(255,235,109)
        elif mash:
            rgb = paint([(152,80,20),(230,164,72),(255,222,137),(255,249,200)],.36+.44*t+.25*sin(6*a+22*r)*r+.13*sin(14*a)*r)
        else:
            rgb = paint([(127,39,17),(235,76,9),(254,136,31),(255,206,88)],.5+.16*cos(20*r+sin(4*a))+.13*cos(5*a)*r-.5*np.exp(-t*26))
        if not honey:
            for j in range(80):
                u,v = rng.uniform(-72,72,2)
                rot = rng.uniform(0,tau)
                dx,dy = x-u,y-v
                h,w = (1.1,3.1) if mash else rng.uniform(2,8,2)
                q=((dx*cos(rot)+dy*sin(rot))/w)**4+((dy*cos(rot)-dx*sin(rot))/h)**4
                rgb[q<1.2]=(126,75,15)
                rgb[q<.76]=[(80,145,30),(136,191,37),(255,212,107),(255,107,23)][j%(2 if mash else 4)]
                rgb[(q<.6)&(dy>.25*h)]=(194,225,99) if j%(2 if mash else 4)<2 else (255,246,168)
        return rgb
    bake(name,shape,colors,25,112)


for key in ('WildHoney','WhippedMash','SquashSoup'):
    pool(key)


def projectile(name, profile, bend, lobes, palette):
    def profile_at(t):
        return [np.interp(t,np.linspace(0,1,len(profile)),v) for v in zip(*profile)]
    def shape(a,t):
        x,r = profile_at(t)
        r = r*(1+lobes[0]*cos(a*lobes[1]+t*lobes[2]))
        return x,r*cos(a),bend(t)+r*sin(a)
    def colors(a,t):
        h=.37+.27*sin(a-.2)+.18*cos(a*lobes[1]+t*lobes[2])+.22*t
        rgb=paint(palette,h)
        if name in ('HotPepper','CactusBarb'):
            rgb[t<.26]=paint([(34,81,7),(92,174,20),(226,241,66)],h[t<.26])
        if name=='SunSeed':
            rgb[cos(8*a)>.32]=(255,222,109)
        if name=='SparkRoot':
            rgb[sin(2*a+25*t)>.74]=(255,254,165)
        rgb[(abs(a-1.98+.23*sin(t*4))<.10)&(sin(4*t-.6)>.69)]=(255,255,221)
        return rgb
    bake(name,shape,colors,32,30)


projectile('Nectar',[(-22,.03),(-13,1.9),(-9,4),(-6,8),(0,11),(6,11.2),(11,9),(14,5),(15,.04)],lambda t:6*(1-t)**3,(.04,3,2),[(155,47,0),(248,115,0),(255,204,8),(255,253,124)])
projectile('IceBud',[(-21,.02),(-15,5),(-12,9),(-7,11),(1,10),(20,.05)],lambda t:0,(.39,5,1),[(19,46,135),(51,204,255),(190,253,255),(244,255,255)])
projectile('HotPepper',[(-25,.05),(-20,2),(-16,3),(-15,7),(-11,9),(-6,9),(1,8),(9,6),(17,4),(23,.05)],lambda t:9*sin(4*t-.9),(.12,3,1),[(119,11,24),(237,30,6),(255,90,12),(255,201,54)])
projectile('CactusBarb',[(-25,.05),(-18,7),(-13,5),(-9,8),(-5,6),(2,4),(23,.03)],lambda t:2*sin(t*3),(.21,5,1),[(88,31,3),(213,90,27),(255,221,84),(255,255,220)])
projectile('SunSeed',[(-16,.03),(-14,6),(-10,9),(-3,10),(5,8),(19,.03)],lambda t:0,(.08,8,0),[(45,17,6),(88,44,11),(174,111,24)])
projectile('SparkRoot',[(-18,.03),(-8,4),(-5,10),(5,11),(13,8),(16,.06)],lambda t:5*cos(t*6),(.13,3,4),[(23,36,137),(78,88,254),(85,225,255),(235,255,255)])
