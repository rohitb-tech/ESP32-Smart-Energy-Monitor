// Exercise the actual inline script with a minimal DOM and synthetic API.
const vm=require('node:vm'),assert=require('node:assert/strict');
const code=require('node:fs').readFileSync(__dirname+'/dashboard.html','utf8').split('<script>')[1].split('</script>')[0];
async function test(){
 const nodes={},ctx=new Proxy({},{get:()=>()=>{}});
 const get=id=>nodes[id]??={value:({window:'60',rate:'8',limit:'0.18'})[id],clientWidth:350,clientHeight:200,getContext:()=>ctx};
 let csv;
 const c={location:{protocol:'file:'},document:{getElementById:get,createElement:()=>({click(){}})},devicePixelRatio:1,window:{},setTimeout(){},Blob,URL:{createObjectURL(b){csv=b}},AbortSignal};
 vm.createContext(c);
 vm.runInContext(code,c);
 assert.equal(get('status').textContent,'Simulated data');
 get('limit').value='0';get('limit').oninput();assert.equal(get('alert').textContent,'Above power limit');
 get('save').onclick();const data=await csv.text();assert.equal(data.split('\n').length,61);
 require('node:fs').writeFileSync('demo-output.csv',data);
 c.location.protocol='http:';c.location.pathname='/';
 c.fetch=async()=>({ok:true,json:async()=>({sec:2,v:5,a:.1,w:.5,wh:1})});
 const live={...c};vm.runInNewContext(code,live);await new Promise(r=>setImmediate(r));assert.equal(get("power").textContent,"0.500 W");assert.equal(get("cost").textContent,"₹0.0080000");live.fetch=async()=>({ok:false});await live.tick();assert.equal(get("alert").textContent,"Readings unavailable");
}
test().then(()=>console.log('Dashboard logic passed')).catch(e=>{console.error(e);process.exitCode=1});
