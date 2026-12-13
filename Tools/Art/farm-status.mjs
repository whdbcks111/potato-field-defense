// node Tools/Art/farm-status.mjs <PixelFX 경로> <출력 경로>
// Patch PixelFX 5294518 및 Hugo Duprez의 MIT 효과. 출처와 라이선스는 docs/farm-content.md 참고.
import {join,resolve} from 'node:path'
import {pathToFileURL} from 'node:url'
const root=resolve(process.argv[2]),out=resolve(process.argv[3])
const lib=(path)=>import(pathToFileURL(join(root,path)))
const {renderFrames,spriteSheet,contactSheet,save}=await lib('tools/lib/fxlib.mjs')
const {fit,Rng,hex,TAU}=await lib('src/core/index.js')
const {burn,hotFirst,noiseFor}=await lib('src/fx/fire/_lib.js')
const {snowflake,flakeDesign}=await lib('src/fx/ice/_lib.js')
function sheet(id,draw,duration=1.2,loop=true){
 const meta={name:id,size:[80,80],origin:[40,40],loop,duration,options:{},bg:'dark',fps:30,tags:[]}
 const fx={id:'farm/'+id,meta,mod:{meta,draw}}
 const r=renderFrames(fx,{actor:false})
 const pack=spriteSheet(fx,r,id)
 save(join(out,id+'.png'),pack.png)
 save(join(out,id+'.json'),JSON.stringify(pack.json))
 save(join(out,id+'-view.png'),contactSheet(fx,r,{max:5,zoom:1}))
}
const H=hotFirst(fit(['#601721','#ac2310','#ef3010','#ff670f','#ff9e19','#ffd139','#ffeb62','#fff9cb','#ffffff'],9))
const NL=noiseFor(1.2)
sheet('Flames',(p,t)=>{
 for (const side of [-1,1]) {
   const S=side===1?4:23
   burn(p,t,[[-4,-1,.65,2,1],[3,-1,.76,2,1],[-1,0,1,3.3,0]],{
    H,D:1.2,NL,S,x:side*20,y:21,height:33,lean:side*.16,spread:6,puffs:9,licks:5,
    smoke:2,smokeSize:1.8,smokeLife:[.35,.6],embers:9,glowR:13,glow:.85,wind:side*4})
 }
})
const cold=fit(['#162568','#2346ac','#2d7ae8','#4daaf6','#76ebff','#a6fcff','#ecffff','#ffffff'],8)
const rng=new Rng(32),crystals=Array.from({length:6},()=>flakeDesign(rng))
sheet('IceShards',(p,t)=>{
 for(let i=0;i<6;i++){
   const f=(t/1.2+i/6)%1,a=TAU*f
   const x=28*Math.cos(a),y=8*Math.sin(a)+Math.cos(3*a)*4
   snowflake(p,x,y,6+Math.sin(3*a)*2.2,a*2,crystals[i],cold,{hot:.24})
   p.light(x,y,cold[5],.42)
 }
})
sheet('StickyDrops',(p,t)=>{
 for(let i=0;i<8;i++){
   const f=(t/1.2+i/8)%1,x=28*Math.sin(4*i+.15*f),y=35*f-18
   const r=4.8*Math.sin(f*Math.PI)
   if(r<.75)continue
   p.line(x,y,x,y-r*2.5,hex('#ffc109'))
   p.circle(x,y,r,hex('#bb5200'))
   p.circle(x,y-.7,r*.82,hex('#ffae00'))
   p.circle(x-.9,y-1.5,r*.54,hex('#fff497'))
 }
})
sheet('Blossom',(p,t)=>{
 const a=TAU*t/1.2
 for(const side of [-1,1]){
   const x=side*26,y=6*Math.sin(a+side)
   for(let i=0;i<5;i++){
     const u=x+5*Math.sin(a+i*TAU/5),v=y+5*Math.cos(a+i*TAU/5)
     p.circle(u,v,4.4,hex('#862279'))
     p.circle(u,v-1,3.6,hex('#ff93f7'))
     p.circle(u,v-2,2,hex('#fff1ff'))
   }
   p.circle(x,y,3.7,hex('#ffcf26'))
   p.line(x-4,y+11,x,y+16,hex('#9a238d'))
   p.line(x,y+16,x+4,y+11,hex('#9a238d'))
 }
})
sheet('Sizzle',(p,t)=>{
 for(let i=-1;i<2;i++)for(let j=0;j<15;j++){
  const f=t*2-j*.033
  if(f<0||f>.98) continue
  const x=13*i+5*Math.sin(10*f+i),y=28-50*f
  p.circle(x,y,1.3+1.5*f,hex('#fffade'),Math.sin(f*Math.PI))
 }
},.72,false)
sheet('Shock',(p,t)=>{
 const k=t/.46
 for(let j=0;j<2;j++){
  const r=(k-j*.2)*34
  if(r<=0)continue
  for(let i=0;i<200;i++){
   const a=i*TAU/200
   p.circle(Math.sin(a)*r,Math.cos(a)*r*.7,1.6-k,hex(j?'#ffbf32':'#fff899'),1-k*k)
  }
 }
},.46,false)
sheet('Rally',(p,t)=>{
 for(const side of [-1,1])for(let j=0;j<2;j++)for(let k=-6;k<=6;k++){
   const x=side*22+k,y=18-42*t+Math.abs(k)+j*8
   p.circle(x,y,2.1,hex('#5c8010'))
   p.circle(x,y-1,1.3,hex('#e8ff55'))
 }
},.65,false)

// 충돌점에서 퍼지는 꿀방울, 수프, 씨앗과 바삭한 조각은 재질별로 튀는 높이와 회전을 달리한다.
function scatter(key,count,range,lift,fall,swatch) {
 const [dark,body,bright]=swatch.map(hex)
 sheet(key,(p,t)=>{
   const m=t/.56
   for(let i=0;i<count;i++){
     const theta=i*2.39996, f=m*(1+.2*Math.sin(i*7))
     const x=range*Math.sin(theta)*(1-(1-f)**3)
     const y=12*Math.cos(theta)*f-lift*f*(1-f)+fall*f*f
     const w=(1-f)*3.2+1.1
     if(f>=1||Math.abs(y)>35)continue
     const turn=key==='Soup'||key==='Drip'?theta:theta+f*6
     for(let j=0;j<5;j++){
       const d=j*w*.49
       const u=x+Math.cos(turn)*d,v=y+Math.sin(turn)*d
       p.circle(u,v,w+.6,dark)
       p.circle(u,v-.6,w,j===4?bright:body)
     }
   }
 },.56,false)
}
scatter('Drip',9,27,72,27,['#bc4b02','#ffad00','#fff18e'])
scatter('Soup',13,29,105,28,['#b33b0a','#ff7520','#ffd66e'])
scatter('Sunburst',14,28,53,20,['#b53a00','#ffad06','#fff9ad'])
scatter('Chip',8,23,78,14,['#b86e19','#ffc948','#fff5ca'])
scatter('Leaves',7,25,97,20,['#357728','#81bc31','#e4ff94'])
sheet('Gust',(p,t)=>{
 const k=t/.67
 for(let i=0;i<3;i++)for(let j=0;j<56;j++){
  const a=TAU*(1.8*k+i/3-j*.009)
  const radius=7+i*7+11*k-3*j/56
  const x=Math.cos(a)*radius,y=Math.sin(a)*radius*.44+13-i*9-11*k+j*.15
  const w=(1-j/56)*2.4*(1-k*k)
  p.circle(x,y,w+.5,hex('#338eb5'))
  p.circle(x,y-.65,w,hex('#f6ffff'))
 }
},.67,false)
sheet('Chili',(p,t)=>{
 const k=t/.44
 for(let i=0;i<11;i++)for(let j=0;j<6;j++){
    const a=TAU*i/11,f=k*(1-j*.06)
    const x=31*Math.sin(a)*f,y=25*Math.cos(a)*f-11*f*f
    const w=(1-k)*3.7
    p.circle(x,y,w,hex(j<2?'#f24d0a':j<4?'#ff9812':'#fff073'))
 }
},.44,false)
sheet('Thunder',(p,t)=>{
 for(let i=0;i<7;i++){
   const a=TAU*i/7+Math.floor(t*22)*.7
   const points=[[0,0],[9,-3],[14,4],[18,0],[31,5]]
   for(let j=1;j<points.length;j++){
     for(let l=0;l<10;l++){
       const u=l/10, k=Math.sin(.23+t/.35*2.87)
       const [x,y]=points[j].map((v,d)=>((1-u)*points[j-1][d]+u*v)*k)
       const xx=x*Math.cos(a)+y*Math.sin(a),yy=-x*Math.sin(a)+y*Math.cos(a)
       p.circle(xx,yy,2,hex('#3c64ff'))
       p.circle(xx,yy,1,hex('#e2ffff'))
     }
   }
 }
},.35,false)
