(()=>{
const $=id=>document.getElementById(id)
const styles=['VCA','FET','Optical','Vari-Mu']
const presets=[[0,-18,4,10,150,6,60,100],[1,-24,8,.2,80,3,24,25],[2,-22,3,12,250,9,10,100],[3,-16,2,30,400,12,6,100],[0,-24,4,2,120,3,12,100]]
const defs={threshold:[-60,0,-18],ratio:[1,20,4],attack:[.02,100,10,true],release:[20,2000,150,true],knee:[0,24,6],range:[0,60,60],mix:[0,100,100],makeup:[-18,18,0],output:[-18,18,0]}
let p,frames,cursor=140,frozen=false
const pressed=(el,b)=>el.setAttribute('aria-pressed',!!b)
const limit=x=>Math.max(0,Math.min(1,x))
function preset(i){
 $('scene').selectedIndex=i
 const [s,threshold,ratio,attack,release,knee,range,mix]=presets[i%5]
 p={scene:i%5,style:styles[s],threshold,ratio,attack,release,knee,range,mix,makeup:0,output:0,auto:false,external:i===4,connected:true,bypass:false,listen:false}
 for(const k of ['hp','lp']){$(k).value=k==='hp'?100:8000;$(k+'On').checked=false}
 render()
}
$('scene').onchange=e=>preset(e.target.selectedIndex)
$('next').onclick=()=>preset(($('scene').selectedIndex+1)%6)
$('prev').onclick=()=>preset(($('scene').selectedIndex+5)%6)
for(const name of styles){
 const b=document.createElement('button');b.textContent=name
 b.onclick=()=>{p.style=name;render()};$('styles').append(b)
}
const knobs={}
function knob(k){
 const [lo,hi,init,log]=defs[k],el=document.createElement('div')
 const title=k[0].toUpperCase()+k.slice(1)
 el.className='knob';el.id=k;el.tabIndex=0;el.setAttribute('role','slider')
 for(const [a,v] of Object.entries({label:title,valuemin:lo,valuemax:hi}))el.setAttribute('aria-'+a,v)
 el.innerHTML='<b>'+title+'</b><div class="dial"><i></i></div><span></span>'
 const pos=()=>log?Math.log(p[k]/lo)/Math.log(hi/lo):(p[k]-lo)/(hi-lo)
 function move(x){
  const v=log?lo*(hi/lo)**limit(x):lo+(hi-lo)*limit(x)
  p[k]=+v.toFixed(k==='attack'&&v<1?2:k==='mix'||k==='release'?0:1);render()
 }
 let y,start
 el.onpointerdown=e=>{y=e.clientY;start=pos();el.setPointerCapture(e.pointerId)}
 el.onpointermove=e=>{if(el.hasPointerCapture(e.pointerId))move(start+(y-e.clientY)/(e.shiftKey?1500:160))}
 el.ondblclick=()=>{p[k]=init;render()}
 el.onkeydown=e=>{
  if(e.key==='Home'||e.key==='End')move(e.key==='End'?1:0)
  else if(e.key.startsWith('Arrow'))move(pos()+(['ArrowUp','ArrowRight'].includes(e.key)?1:-1)/(e.shiftKey?500:50))
  else return
  e.preventDefault()
 }
 knobs[k]=()=>{
  const text=p[k]+(k==='ratio'?':1':k==='mix'?' %':log?' ms':' dB')
  el.style.setProperty('--a',pos()*270+'deg');el.lastChild.textContent=text
  el.setAttribute('aria-valuenow',p[k]);el.setAttribute('aria-valuetext',text)
 }
 return el
}
for(const [title,...keys] of [['Compression','threshold','ratio'],['Timing','attack','release'],['Blend & level','mix','makeup','output']]){
 const bank=document.createElement('div');bank.className='bank';bank.innerHTML=title+'<div class="knobs"></div>'
 bank.lastChild.append(...keys.map(knob));$('primary').append(bank)
}
$('secondary').prepend(knob('knee'),knob('range'))
for(const [name,color] of [['In','#92cce9'],['GR','#ffa45f'],['Out','#92cce9']]){
 $('meters').insertAdjacentHTML('beforeend','<div class="meter" style="--ink:'+color+'">'+name+'<div class="track"><i></i></div><b></b></div>')
}
function paint(){
 drawGraphs(p,frames,cursor)
 const f=frames[cursor]
 document.querySelectorAll('.meter').forEach((el,i)=>{
  const v=[f.input,f.gr,f.out][i]
  el.querySelector('i').style.height=limit(i===1?v/24:1+v/60)*100+'%'
  el.lastChild.textContent=v<=-90?'−∞':v.toFixed(1)
 })
 $('amount').textContent='+'+f.auto.toFixed(1)+' dB'
}
function render(){
 for(const k of ['hp','lp']){
  p[k]=$(k+'On').checked?+$(k).value:0
  $(k+'Val').textContent=$(k).value+' Hz'
 }
 for(const update of Object.values(knobs))update()
 for(const b of $('styles').children)pressed(b,p.style===b.textContent)
 for(const k of ['bypass','auto','listen','external'])pressed($(k),p[k])
 pressed($('internal'),!p.external);pressed($('freeze'),frozen)
 $('freeze').textContent=frozen?'Resume':'Freeze'
 $('state').textContent=p.bypass?'Bypassed · GR 0 dB':p.external&&!p.connected?'No external bus':p.listen?'Listening to detector':''
 $('bus').hidden=!p.external;$('bus').textContent=p.connected?'Disconnect':'Connect'
 $('listen').disabled=p.bypass
 $('sc').textContent='Side Chain  ·  '+(p.external?'External':'Internal')+(p.hp?' · HP '+p.hp:'')+(p.lp?' · LP '+p.lp:'')+($('drawer').hidden?'  ▾':'  ▴')
 $('sc').setAttribute('aria-expanded',!$('drawer').hidden)
 frames=simulate(p);paint()
}
for(const k of ['hp','lp']) {
 $(k+'On').onchange=render
 $(k).oninput=()=>{$(k+'On').checked=true;render()}
}
$('sc').onclick=()=>{$('drawer').hidden=!$('drawer').hidden;p.listen=false;render()}
$('auto').onclick=()=>{p.auto=!p.auto;render()}
$('freeze').onclick=()=>{frozen=!frozen;render()}
$('bypass').onclick=()=>{p.bypass=!p.bypass;p.listen=false;render()}
$('bus').onclick=()=>{p.connected=!p.connected;render()}
for(const k of ['internal','external'])$(k).onclick=()=>{p.external=k==='external';render()}
const listen=b=>{p.listen=b&&!p.bypass;render()}
$('listen').onpointerdown=e=>{e.target.setPointerCapture(e.pointerId);listen(true)}
$('listen').onlostpointercapture=()=>listen(false)
$('listen').onkeydown=e=>{if(e.key===' ')listen(true)}
$('listen').onkeyup=$('listen').onblur=()=>listen(false)
const h=$('history')
function drag(e){p.threshold=+Math.max(-60,Math.min(0,thresholdAt(e.clientY-h.getBoundingClientRect().top))).toFixed(1);render()}
h.onpointerdown=e=>{h.setPointerCapture(e.pointerId);drag(e)}
h.onpointermove=e=>{if(h.hasPointerCapture(e.pointerId))drag(e)}
h.ondblclick=()=>{p.threshold=-18;render()}
preset(0)
document.fonts.ready.then(paint)
let last=performance.now()
function tick(now){
 if(now-last>=33){
  if(!frozen){cursor=(cursor+Math.floor((now-last)/10))%400;paint()}
  last+=Math.floor((now-last)/10)*10
 }
 requestAnimationFrame(tick)
}
requestAnimationFrame(tick)
})()
