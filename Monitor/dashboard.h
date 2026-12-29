const char PAGE[] PROGMEM = R"PAGE(<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Current • DC energy monitor</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#f2f5f4;color:#132f32;font:15px system-ui;font-variant-numeric:tabular-nums}main{max-width:960px;margin:auto;padding:4vw 20px}header,.row{display:flex;justify-content:space-between;align-items:center;gap:12px;flex-wrap:wrap}header{margin-bottom:28px}strong{font-size:21px;letter-spacing:-.8px}small,label,footer{color:#536c70;font-size:13px}#status{background:#dcebe7;padding:7px 13px;border-radius:24px;font-weight:600}article,section{background:white;border:1px solid #dde5e3;border-radius:19px;padding:21px}article{background:#103a3d;color:white;padding:26px}article small{color:#b9dad6}h1{font-size:52px;letter-spacing:-2px;margin:4px 0}h2{margin:0;font-size:17px}canvas{width:100%;height:200px;margin-top:16px}.stats{display:grid;grid-template-columns:repeat(4,1fr);gap:12px;margin:14px 0}b{display:block;font-size:23px;margin-top:7px}input,button,select{font:inherit;padding:10px;border-radius:9px;border:1px solid #c8d5d3;background:white;color:inherit}input{width:95px;display:block;margin-top:5px}button{cursor:pointer;background:#0b6861;color:white;border:none;padding:12px 18px}section.row{align-items:end}footer{margin:18px 0;line-height:1.65}#alert{color:#aff1c7}#alert.warn{color:#ffd391}select{background:#204f50;border-color:#598687} @media(max-width:680px){.stats{grid-template-columns:1fr 1fr}section,article{padding:15px}main{padding:18px 12px}b{font-size:20px}h1{font-size:42px}}
</style>
<main><header><strong>⚡ Current / DC monitor</strong><span id="status">Connecting</span></header>
<article><div class="row"><div><small>Load power</small><h1 id="power">— W</h1></div><span id="alert" role="status"></span></div>
<canvas id="plot" aria-label="Power in watts over recent samples"></canvas>
<div class="row"><small id="range"></small><select id="window" aria-label="History window"><option value="60">60 samples</option><option value="300">300 samples</option><option value="3600">3,600 samples</option></select></div></article>
<div class="stats"><section><small>Voltage</small><b id="volts">—</b></section><section><small>Current</small><b id="amps">—</b></section><section><small>Session energy</small><b id="energy">—</b></section><section><small>Estimated cost</small><b id="cost">—</b></section></div>
<section class="row"><label>Tariff · ₹/kWh<input id="rate" type="number" min="0" step=".1" value="8"></label><label>Alert above · W<input id="limit" type="number" min="0" step=".01" value=".18"></label><div><small>Peak in view</small><b id="peak">—</b></div><button id="save">Export CSV</button></section>
<footer id="note"></footer></main>
<script>
const el=id=>document.getElementById(id),demo=location.protocol==='file:'||location.pathname.endsWith('/dashboard.html');
let rows=[],wh=0,last=0,online=false;
function sample(t){
 const v=5+.02*Math.sin(t/6),a=.025+.006*Math.sin(t/3)+.014*(t%36<10);
 return {v,a,w:v*a};
}
function simulate(t){
 const x=sample(t);
 if(last)wh+=x.w*(t-last)/3600;
 last=t;return {...x,wh,sec:t};
}
function record(x){
 rows.push({...x,time:new Date().toISOString()});
 if(rows.length>3600)rows.shift();
}
function draw(){
 if(!rows.length)return;
 const data=rows.slice(-Number(el('window').value)),x=data.at(-1);
 const peak=Math.max(...data.map(r=>r.w)),max=Math.max(.01,peak*1.15);
 const c=el('plot'),w=c.clientWidth,h=c.clientHeight,d=devicePixelRatio||1;
 c.width=w*d;c.height=h*d;const g=c.getContext('2d');g.scale(d,d);
 g.font='12px system-ui';g.fillStyle='#badad5';g.strokeStyle='#335c5d';
 for(let i=0;i<=4;i++){
   let y=10+(h-24)*i/4;g.fillText((max*(1-i/4)).toFixed(3),0,y+4);
   g.beginPath();g.moveTo(46,y);g.lineTo(w,y);g.stroke();
 }
 g.beginPath();data.forEach((r,i)=>g.lineTo(47+i*(w-52)/Math.max(1,data.length-1),10+(h-24)*(1-r.w/max)));
 g.strokeStyle='#77f2c7';g.lineWidth=2.5;g.stroke();
 g.lineTo(w-5,h-14);g.lineTo(47,h-14);g.closePath();g.fillStyle='#77f2c71f';if(data.length>1)g.fill();
 const text=(id,s)=>el(id).textContent=s;
 text('power',online?x.w.toFixed(3)+' W':'— W');text('volts',online?x.v.toFixed(3)+' V':'—');
 text('amps',online?(x.a*1000).toFixed(1)+' mA':'—');text('energy',x.wh.toFixed(5)+' Wh');
 text('cost',el('rate').value!==''&&+el('rate').value>=0?'₹'+(x.wh*el('rate').value/1000).toFixed(7):'Check rate');
 text('peak',peak.toFixed(3)+' W');text('range',data.length+' readings · oldest to newest');
 let high=x.w>+el('limit').value;
 text('alert',!online?'Readings unavailable':el('limit').value===''||+el('limit').value<0?'Check limit':high?'Above power limit':'Within power limit');
 el('alert').className=high?'warn':'';
}
async function tick(){
 try{
 let x;
 if(demo)x=simulate(Math.floor(Date.now()/1000));
 else{
 const response=await fetch('/api',{cache:'no-store',signal:AbortSignal.timeout(3500)});
 if(!response.ok)throw Error();
 x=await response.json();
 if(rows.length&&x.sec<rows.at(-1).sec)rows=[];
 }
 online=true;record(x);el('status').textContent=demo?'Simulated data':'Live · ESP32';
 }catch{online=false;el('status').textContent='Offline · check device'}
 draw();setTimeout(tick,1000);
}
el('save').onclick=()=>{
 if(!rows.length)return;
 const csv=['browser_utc,source,seconds,V,A,W,Wh',...rows.map(r=>[r.time,demo?'demo':'device',r.sec,r.v,r.a,r.w,r.wh].join(','))].join('\n');
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([csv],{type:'text/csv'}));a.download='current-'+Date.now()+'.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),2000);
};
for(const id of ['rate','limit','window'])el(id).oninput=draw;
window.onresize=draw;
el('note').textContent=(demo?'Demo with 59 seconds of synthetic history. ':'Live session since device boot. ')+ 'The browser keeps up to 3,600 readings until reload. Export before closing. Cost uses the selected flat tariff and excludes conversion losses and fees.';
if(demo)for(let i=59;i>0;i--){let t=Math.floor(Date.now()/1000)-i;record(simulate(t));rows.at(-1).time=new Date(t*1000).toISOString()}
tick();
</script></html>
)PAGE";
