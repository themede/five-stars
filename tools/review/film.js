// node tools/review/film.js <round> [case,case] : the films of the three reviews in docs/body/ROUND2.md, one game at a
// time, each case in its own folder, and one contact sheet per case: build_review/<tag>/<round>/<case>.png.
// TAG=after names the build looked at, HZ=30 the step, EXE another person.exe, SHEETS=1 only draws the sheets again.
const fs=require('fs'),path=require('path'),{spawnSync,execSync}=require('child_process');
const root=path.join(__dirname,'../..'),EXE=path.resolve(process.env.EXE||path.join(root,'build/person.exe')),TAG=process.env.TAG||'now',HZ=+(process.env.HZ||60);
const SMALL='-notraffic -nohud -clear -nowild -res 960x540 -quality medium';
const bump=(a,more='')=>[`-touchdemo 6 -bump ${a} -fists ${more} ${SMALL}`,5.6,3];
// args, when the film ends (-shot), how many of its last seconds go on the sheet (FROM and TO, shares of the film, choose others)
const CASES={
 1:{walk_front:bump('0,0,0,0,1'),jog_front:bump('1,0,0,0,1'),jog_back:bump('1,180,0,0,1'),sprint_front:bump('2,0,0,0,1'),sprint_side:bump('2,90,0,0,1'),sprint_back:bump('2,180,0,0,1'),jog_crowd:bump('1,0,0,0,9'),sprint_crowd:bump('2,0,0,0,9'),
  sprint_player:bump('2,0,0,0,1','-herocam'),crowd_player:bump('2,0,0,0,9','-herocam'),lying:[`-touchdemo 4 -wallgait 2 ${SMALL}`,6,4],wall:[`-walldemo -wallkind 0 -wallgait 2 ${SMALL}`,5,3.5],post:[`-walldemo -wallkind 1 -wallgait 2 ${SMALL}`,5,3.5],bench:[`-walldemo -wallkind 2 -wallgait 2 ${SMALL}`,5,3.5]},
 2:{trip_jog:[`-tripdemo 1,1 ${SMALL}`,4.5,3.5],trip_sprint:[`-tripdemo 2,1 ${SMALL}`,4.5,3.5],rise_front:[`-risedemo 0 ${SMALL}`,7,6],rise_back:[`-risedemo 180 ${SMALL}`,7,6],drop_1:[`-dropdemo 1.6,1 ${SMALL}`,5,4],drop_2:[`-dropdemo 3.2,2 ${SMALL}`,5,4],drop_4:[`-dropdemo 6,1 ${SMALL}`,8,7],
  box_low:[`-village -wallyard 0.8,3,5,0.7 -keys _0.1,j0.01,_3 ${SMALL}`,4,3.5],box_chest:[`-village -wallyard 1.3,3,5,0.7 -keys _0.1,j0.01,_3 ${SMALL}`,4,3.5],box_run:[`-village -wallyard 1.0,3,5,5 -keys fw1.2,j0.01,w1,_1 ${SMALL}`,4.5,4],wall_high:[`-village -wallyard 2.3,3,5,0.7 -keys _0.1,j0.01,_0.9,j0.05,_3 ${SMALL}`,5.5,5]},
 // with the player's own camera, moves one after another; bones.csv is where he was in every frame
 3:{city_run:[`-keys w1.5,fw3,fwj0.02,fw1.5,wr0.6,w1.5,fwl0.9,fw3,fwr0.5,fw2,ow2,_1 -bones bones.csv ${SMALL}`,17,17],
  city_street:[`-at -30,-58,0 -keys fw3,wl0.5,w2,wj0.02,w1.5,fwd1.5,fwa1.5,s1,fw3,_1 -bones bones.csv ${SMALL}`,15,15],
  city_walk:[`-at 0,20,180 -keys ow3,owl0.5,ow2,w2,owr0.8,ow3,s1.5,_1.5 -bones bones.csv ${SMALL}`,14,14]},
 // the same for a short and a tall one, and stairs
 4:{box_short:[`-tall 1.55 -village -wallyard 1.3,3,5,0.7 -keys _0.1,j0.01,_3 ${SMALL}`,4,3.5],box_tall:[`-tall 1.96 -village -wallyard 1.3,3,5,0.7 -keys _0.1,j0.01,_3 ${SMALL}`,4,3.5],
  rise_short:[`-tall 1.55 -risedemo 0 ${SMALL}`,6,5],rise_tall:[`-tall 1.96 -risedemo 180 ${SMALL}`,6.5,5.5],stairs:[`-stairdemo ${SMALL}`,8,7]}};
const [round,only]=process.argv.slice(2),out=path.join(root,'build_review',TAG,round);
const load=()=>{try{return +execSync('nvidia-smi --query-gpu=utilization.gpu --format=csv,noheader,nounits').toString()}catch(e){return 0}},nap=ms=>Atomics.wait(new Int32Array(new SharedArrayBuffer(4)),0,0,ms);
for(const[c,[args,shot,seq]]of Object.entries(CASES[round])){if(only&&!only.split(',').includes(c))continue;const d=path.join(out,c);fs.mkdirSync(d,{recursive:true});
 if(!process.env.SHEETS){for(const f of fs.readdirSync(d))if(/^shot.*bmp$/.test(f))fs.unlinkSync(path.join(d,f));for(let i=0;i<30&&load()>=60;i++)nap(2000);
  const t=Date.now(),r=spawnSync(EXE,[...args.split(' ').filter(Boolean),'-shot',''+shot,'-sequence',''+Math.max(1,Math.round(HZ/20)),'-hz',''+HZ],{cwd:d,timeout:240000,windowsHide:true});console.log(c,'exit',r.status,r.signal||'',((Date.now()-t)/1000).toFixed(0)+' s',fs.readdirSync(d).filter(f=>/^shot.*bmp$/.test(f)).length+' frames',fs.readdirSync(d).filter(f=>/txt$/.test(f)).join(' '))}
 const f=fs.readdirSync(d).filter(x=>/^shot.*bmp$/.test(x)).sort((a,b)=>a.replace(/\D/g,'')-b.replace(/\D/g,''));if(!f.length)continue;
 const n=+(process.env.N||16),cols=4,C=[480,270],R=Math.ceil(n/cols),W=C[0]*cols,im=new Uint8Array(W*C[1]*R*3),A=+(process.env.FROM||Math.max(0,1-seq/shot)),B=+(process.env.TO||1);
 for(let i=0;i<n;i++){const b=fs.readFileSync(path.join(d,f[Math.round((A+(B-A)*i/(n-1))*(f.length-1))])),o=b.readUInt32LE(10),w=b.readInt32LE(18),h0=b.readInt32LE(22),h=Math.abs(h0),bp=b.readUInt16LE(28)/8,st=(w*bp+3)&~3;
  for(let y=0;y<C[1];y++)for(let x=0;x<C[0];x++){const X=Math.min(w-1,x*w/C[0]|0),Y=Math.min(h-1,y*h/C[1]|0),q=((Math.floor(i/cols)*C[1]+y)*W+(i%cols)*C[0]+x)*3;for(let k=0;k<3;k++){let s=0;for(const[u,v]of[[0,0],[1,0],[0,1],[1,1]])s+=b[o+(h0>0?h-1-Math.min(h-1,Y+v):Math.min(h-1,Y+v))*st+Math.min(w-1,X+u)*bp+2-k];im[q+k]=x&&y?s/4:255}}}
 const src=fs.readFileSync(path.join(root,'tools/people_look/clay.js'),'utf8').split('const S=560')[0].replace('const out=process.argv[2];',''),m={};new Function('require','m',src+';m.png=png')(require,m);m.png(path.join(out,c+'.png'),W,C[1]*R,im)}
