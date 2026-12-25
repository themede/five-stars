// node tools/people_look/fit_body.js [man woman] : the bodies under the clothes. The CC0 MakeHuman body is given the
// figure of a man and of a woman, stood on the joints of the game's reference rig with the arms down, brought to the
// measured girths (src/anim/BodyPlan.cpp, ANSUR II) and joined to the fitted head vertex by vertex.
// Writes forge/lib/people/makehuman/<who>.body. Metres, bind pose, +z is the front.
const fs=require('fs'),path=require('path');const H=require('./fit_head.js');const DIR=path.join(__dirname,'../../forge/lib/people/makehuman/');
const OBJ=path.join(__dirname,'../../forge/lib/portrait/makehuman/base.obj');
const sst=(a,b,x)=>{const t=Math.min(1,Math.max(0,(x-a)/(b-a)));return t*t*(3-2*t)},mix=(a,b,t)=>a+(b-a)*t;
const V0=[],F=[];{let g='';for(const l of fs.readFileSync(OBJ,'utf8').split(/\r?\n/)){const a=l.trim().split(/\s+/);if(a[0]=='v')V0.push(a.slice(1,4).map(Number));else if(a[0]=='g')g=a[1];else if(a[0]=='f'&&g=='body')F.push(a.slice(1).map(q=>+q.split('/')[0]-1))}}
const NB=1+Math.max(...F.flat());
const target=n=>fs.readFileSync(DIR+n+'.target','utf8').split(/\r?\n/).filter(l=>l&&l[0]!='#').map(l=>l.trim().split(/\s+/).map(Number));
const skel=JSON.parse(fs.readFileSync(DIR+'default.mhskel')),wts=JSON.parse(fs.readFileSync(DIR+'default_weights.mhw')).weights;
// what each vertex hangs on: trunk, and per side upper arm, forearm, hand, thigh, shin, foot, toes
const GR=[['trunk',/^(root|spine|pelvis|breast|clavicle|shoulder)/],['neck',/^(neck|head|jaw|tongue|oris|levator|oculi|orbic|risor|special|eye)/],['uarm',/^upperarm/],['farm',/^lowerarm/],['hand',/^(wrist|finger|metacarpal)/],['thigh',/^upperleg/],['shin',/^lowerleg/],['foot',/^foot/],['toe',/^toe/]];
const W=Array.from({length:NB},()=>new Float64Array(GR.length));
for(const b in wts){const g=GR.findIndex(q=>q[1].test(b));if(g<0)throw new Error('bone '+b);for(const[i,w]of wts[b])if(i<NB)W[i][g]+=w}
for(const w of W){let s=0;for(const x of w)s+=x;if(!s){w[0]=1;s=1}for(let k=0;k<w.length;k++)w[k]/=s}
const nb=Array.from({length:NB},()=>new Set());for(const q of F)q.forEach((a,k)=>{nb[a].add(q[(k+1)%4]);nb[a].add(q[(k+3)%4])});
// softer at the shoulder and the hip, where the bind pose is far from the pose of the base
for(let it=0;it<6;it++){const N=W.map((w,i)=>{if(!nb[i].size)return w;const o=new Float64Array(w.length);for(const j of nb[i])for(let k=0;k<o.length;k++)o[k]+=W[j][k]/nb[i].size;return o.map((x,k)=>mix(w[k],x,.5))});N.forEach((w,i)=>W[i]=w)}
const RIG={hip:[.095,.93,0],knee:[.095,.5,0],ankle:[.095,.09,0],shoulder:[.175,1.45,0],elbow:[.175,1.17,0],wrist:[.175,.92,0]};
const PEOPLE={
 // girths in shares of 1.79 m (adult column) for the BMI and the build of the two leads
 man:{f:0,pit:'1,12',t:[['caucasian-male-young',1],['universal-male-young-maxmuscle-averageweight',.42]],shoulder:.176,
  girth:{hips:.960,waist:.795,chest:1.005,arm:.318,forearm:.285,thigh:.575,calf:.372,ankle:.223}},
 woman:{f:1,pit:'0,16',t:[['caucasian-female-young',1],['universal-female-young-maxmuscle-averageweight',.18]],shoulder:.163,
  girth:{hips:1.000,waist:.700,chest:.915,arm:.275,forearm:.245,thigh:.595,calf:.372,ankle:.222}}};
for(const w of['man','woman'])PEOPLE['ped_'+w]={...PEOPLE[w],head:'ped_'+w};
const sub=(a,b)=>a.map((x,i)=>x-b[i]),len=a=>Math.hypot(...a),dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
// smallest turn that takes direction a to direction b
function turn(a,b){const c=cross(a,b),d=dot(a,b),k=1/(1+d);return p=>{const e=cross(c,p),g=cross(c,e);return p.map((x,i)=>x+e[i]+g[i]*k)}}
const unit=a=>{const l=len(a);return a.map(x=>x/l)};
// length of the tape pulled tight round points (x,z)
function hull(P){P=P.slice().sort((a,b)=>a[0]-b[0]||a[1]-b[1]);const h=Q=>{const o=[];for(const p of Q){while(o.length>1&&(o[o.length-1][0]-o[o.length-2][0])*(p[1]-o[o.length-2][1])-(o[o.length-1][1]-o[o.length-2][1])*(p[0]-o[o.length-2][0])<=0)o.pop();o.push(p)}o.pop();return o};const L=[...h(P),...h(P.reverse())];let s=0;L.forEach((p,i)=>{const q=L[(i+1)%L.length];s+=Math.hypot(p[0]-q[0],p[1]-q[1])});return{girth:s,wide:Math.max(...L.map(p=>p[0]))-Math.min(...L.map(p=>p[0])),deep:Math.max(...L.map(p=>p[1]))-Math.min(...L.map(p=>p[1]))}}
const SEAM=+process.env.SEAM||1.56;
const LIMB={arm:[2,3,4],leg:[5,6,7,8]};const armOf=i=>W[i][2]+W[i][3]+W[i][4],legOf=i=>W[i][5]+W[i][6]+W[i][7]+W[i][8];
function cut(v,y,part){const P=[];for(const q of F){if(!q.every(i=>part=='arm'?armOf(i)>.5&&v[i][0]>0:part=='leg'?v[i][0]>0&&armOf(i)<.5:armOf(i)<.45))continue;for(let k=0;k<4;k++){const a=v[q[k]],b=v[q[(k+1)%4]];if((a[1]-y)*(b[1]-y)<0){const t=(y-a[1])/(b[1]-a[1]);P.push([mix(a[0],b[0],t),mix(a[2],b[2],t)])}}}return P.length>4?hull(P):{girth:0,wide:0,deep:0}}
const TAPE={hips:[.90,'trunk'],waist:[1.11,'trunk'],chest:[1.32,'trunk'],arm:[1.30,'arm'],forearm:[1.10,'arm'],thigh:[.78,'leg'],calf:[.37,'leg'],ankle:[.12,'leg']};
exports.fit=function(who){const P=PEOPLE[who],v=V0.map(a=>a.slice());for(const[n,k]of P.t)for(const[i,x,y,z]of target(n)){v[i][0]+=x*k;v[i][1]+=y*k;v[i][2]+=z*k}
 const J=n=>{const a=skel.joints[n+'____head'];return[0,1,2].map(c=>a.reduce((s,i)=>s+v[i][c],0)/a.length)};
 let floor=9;for(let i=0;i<NB;i++)floor=Math.min(floor,v[i][1]);
 const j={hip:J('upperleg01.L'),knee:J('lowerleg01.L'),ankle:J('foot.L'),toe:J('toe1-1.L'),sh:J('upperarm01.L'),el:J('lowerarm01.L'),wr:J('wrist.L'),neck:J('neck01')};
 const sL=(RIG.hip[1]-RIG.ankle[1])/(j.hip[1]-j.ankle[1]),sT=(1.53-RIG.hip[1])/(j.neck[1]-j.hip[1]),s=(sL+sT)/2;
 const tr=p=>[p[0]*s,RIG.hip[1]+(p[1]-j.hip[1])*sT,(p[2]-mix(j.hip[2],j.neck[2],sst(j.hip[1],j.neck[1],p[1])))*s-.018*sst(j.hip[1],j.neck[1],p[1])];
 const seg=(a,b,A,B)=>{const d=sub(b,a),l=len(d),u=d.map(x=>x/l),D=sub(B,A),L=len(D),U=D.map(x=>x/L),R=turn(u,U);return p=>{const q=R(sub(p,a)),h=dot(q,U);return q.map((x,c)=>A[c]+(x-U[c]*h)*s+U[c]*h*L/l)}};
 const shA=[P.shoulder,1.45,0],elA=[mix(P.shoulder,.175,.5),1.17,-.006],wrA=[.177,.92,.002];
 const footAt=p=>{const k=.275/2.72*(P.f?.95:1);const t=sst(0,1.2,p[1]-floor);return[RIG.ankle[0]+(p[0]-j.ankle[0])*k*1.02,(p[1]-floor)*RIG.ankle[1]/(j.ankle[1]-floor)+.001,(p[2]-j.ankle[2])*k]};
 // the feet of the base point outwards; the rig's point ahead
 const fd=unit([j.toe[0]-j.ankle[0],0,j.toe[2]-j.ankle[2]]),fy=Math.atan2(fd[0],fd[2])-.02,cs=Math.cos(-fy),sn=Math.sin(-fy);const straight=p=>{const x=p[0]-j.ankle[0],z=p[2]-j.ankle[2];return[j.ankle[0]+x*cs+z*sn,p[1],j.ankle[2]-x*sn+z*cs]};
 const M=[tr,tr,seg(j.sh,j.el,shA,elA),seg(j.el,j.wr,elA,wrA),seg(j.el,j.wr,elA,wrA),seg(j.hip,j.knee,RIG.hip,RIG.knee),seg(j.knee,j.ankle,RIG.knee,RIG.ankle),p=>footAt(straight(p)),p=>footAt(straight(p))];
 let pos=[];for(let i=0;i<NB;i++){const sg=v[i][0]<0?-1:1,p=[v[i][0]*sg,v[i][1],v[i][2]],o=[0,0,0];W[i].forEach((w,g)=>{if(w>1e-6){const q=M[g](p);for(let c=0;c<3;c++)o[c]+=w*q[c]}});o[0]*=sg;pos[i]=o}
 const smooth=(sel,n,k)=>{for(let it=0;it<n;it++){const N=pos.slice();for(let i=0;i<NB;i++){const w=sel(i);if(w<=0||!nb[i].size)continue;const m=[0,0,0];for(const a of nb[i])for(let c=0;c<3;c++)m[c]+=pos[a][c]/nb[i].size;N[i]=pos[i].map((x,c)=>mix(x,m[c],w*k))}pos=N}};
 // the armpit folds when the arm comes down
 const pit=(process.env['PIT_'+who]||P.pit).split(',').map(Number);smooth(i=>{const a=mix(armOf(i),SOFT[i],pit[0]);return 4*a*(1-a)*sst(1.18,1.26,pos[i][1])},pit[1],.5);
 // The body always wears its kit, so what is under it is a dressmaker's dummy: cloth lies over hollows and tips.
 const kit=i=>{const y=pos[i][1],x=Math.abs(pos[i][0]),t=1-armOf(i);return t*Math.max(sst(.70,.74,y)*sst(1.03,.99,y)*sst(.12,.06,x),P.f?0:.8*sst(1.24,1.28,y)*sst(1.36,1.32,y)*sst(.03,.06,pos[i][2]))};
 const K=Array.from({length:NB},(_,i)=>kit(i));smooth(i=>K[i],P.f?9:6,.6);
 for(let it=0;it<40;it++){const N=pos.slice();for(let i=0;i<NB;i++){if(K[i]<.02||!nb[i].size)continue;const back=pos[i][2]<0?-1:1;let z=0;for(const a of nb[i])z+=pos[a][2]/nb[i].size;if((z-pos[i][2])*back>0&&pos[i][1]>.80)N[i]=[pos[i][0],pos[i][1],mix(pos[i][2],z,.6*K[i])]}pos=N}
 smooth(i=>K[i],3,.5);
 if(P.f){ // under a sports top: the same mass, one soft shape. Averages over 3 cm of skin, so the density of the mesh does not matter
  const A=new Float64Array(NB);for(const q of F){const a=sub(pos[q[2]],pos[q[0]]),b=sub(pos[q[3]],pos[q[1]]),c=len(cross(a,b))/8;for(const i of q)A[i]+=c}
  const S=i=>(1-armOf(i))*sst(1.17,1.23,pos[i][1])*sst(1.47,1.40,pos[i][1])*sst(.0,.035,pos[i][2]);const Z=[];for(let i=0;i<NB;i++)if(pos[i][1]>1.10&&pos[i][1]<1.54&&pos[i][2]>-.03&&armOf(i)<.5)Z.push(i);
  for(let it=0;it<3;it++){const N=pos.slice();for(const i of Z){const k=S(i);if(k<.01)continue;let w=0;const m=[0,0,0];for(const j of Z){const d=(pos[i][0]-pos[j][0])**2+(pos[i][1]-pos[j][1])**2+(pos[i][2]-pos[j][2])**2;if(d>.0036)continue;const g=A[j]*Math.exp(-d/(2*.021**2));w+=g;for(let c=0;c<3;c++)m[c]+=g*pos[j][c]}if(w)N[i]=pos[i].map((x,c)=>mix(x,m[c]/w,k*(c==1?.5:.9)))}pos=N}}
 // girths
 const knots={trunk:['hips','waist','chest'],arm:['forearm','arm'],leg:['ankle','calf','thigh']};
 for(let it=0;it<8;it++){const k={};for(const n in TAPE){const g=cut(pos,...TAPE[n]).girth;k[n]=g>0?Math.pow(P.girth[n]/g,.9):1}
  const at=(set,y)=>{const n=knots[set];if(y<=TAPE[n[0]][0])return k[n[0]];for(let i=1;i<n.length;i++)if(y<=TAPE[n[i]][0])return mix(k[n[i-1]],k[n[i]],sst(TAPE[n[i-1]][0],TAPE[n[i]][0],y));return k[n[n.length-1]]};
  pos=pos.map((p,i)=>{const a=armOf(i),l=legOf(i),t=1-a-l,y=p[1],sg=p[0]<0?-1:1;const kt=mix(at('trunk',y),1,sst(1.38,1.46,y)),ka=mix(1,mix(at('arm',y),1,sst(1.36,1.44,y)),sst(.96,1.04,y)),kl=mix(1,at('leg',y),sst(.07,.12,y));
   const ax=mix(elA[0],shA[0],(y-1.17)/.28),q=[t*p[0]*kt+a*(sg*ax+(p[0]-sg*ax)*ka)+l*(sg*.095+(p[0]-sg*.095)*kl),y,p[2]*(t*kt+a*ka+l*kl)];return q})}
 // the neck is the head's own, vertex by vertex, and the difference dies out over the shoulders
 const seam=new Map(),hr=H.fit(P.head||who),hc=H.cage(hr).pos,hf=H.faces.filter(f=>f.kind<3),drop=[];
 // the head's own cage was drawn in to a tube at its lower end, for collars; the body takes over where the neck is one
 hf.forEach((f,n)=>{if(f.kind!=1&&f.q.reduce((t,a)=>t+pos[a[0]][1],0)/4<SEAM)drop.push(n)});const gone=new Set(drop),inHead=new Set(H.faces.filter(f=>f.kind>2).concat(hf.filter((f,n)=>!gone.has(n))).map(f=>f.q.map(a=>a[0]).join()));const body=F.filter(q=>!inHead.has(q.join()));
 {const hv=new Set(hf.filter((f,n)=>!gone.has(n)).flatMap(f=>f.q.map(a=>a[0])));for(const q of body)for(const i of q)if(hv.has(i))seam.set(i,[hc[i][0]/1000,hc[i][1]/1000+1.678,hc[i][2]/1000])}
 // most of the step is the neck standing elsewhere as a whole: lean the upper trunk to it
 {const m=[0,0];for(const[i,q]of seam)for(let c=0;c<2;c++)m[c]+=(q[c+1]-pos[i][c+1])/seam.size;pos=pos.map((p,i)=>{const t=1-armOf(i);return[p[0],p[1]+m[0]*t*sst(1.42,1.54,p[1]),p[2]+m[1]*mix(1,t,.4)*sst(1.16,1.52,p[1])]})}
 const before=pos;const main=new Set();{const bn=new Map();for(const q of body)q.forEach((a,k)=>{for(const b of[q[(k+1)%4],q[(k+3)%4]]){if(!bn.has(a))bn.set(a,new Set());bn.get(a).add(b)}});const st=[4000].filter(i=>bn.has(i));if(!st.length)st.push([...seam.keys()][0]);while(st.length){const i=st.pop();if(main.has(i))continue;main.add(i);for(const j of bn.get(i))st.push(j)}
  // carry the step at the seam into the body
  let D=pos.map((p,i)=>seam.has(i)?seam.get(i).map((x,c)=>x-p[c]):[0,0,0]),far=0;for(const i of seam.keys())far=Math.max(far,len(D[i]));
  for(let it=0;it<60;it++){const N=D.slice();for(const[i,s]of bn){if(seam.has(i)||pos[i][1]<1.30)continue;const m=[0,0,0];for(const j of s)for(let c=0;c<3;c++)m[c]+=D[j][c]/s.size;const k=.985*sst(1.30,1.42,pos[i][1]);N[i]=m.map(x=>x*k)}D=N}
  pos=pos.map((p,i)=>p.map((x,c)=>x+D[i][c]));P.step=far}
 // inner thighs that were laid against each other stay on their own side
 pos=pos.map((p,i)=>{const o=V0[i][0];if(Math.abs(o)<.1||legOf(i)<.2||p[0]*Math.sign(o)>=.002)return p;return[Math.sign(o)*.002,p[1],p[2]]});
 smooth(i=>legOf(i)<.02&&Math.abs(V0[i][0])>1.2?0:sst(.68,.74,pos[i][1])*sst(.92,.87,pos[i][1])*sst(.035,.01,Math.abs(pos[i][0]))*(Math.abs(V0[i][0])<.01?0:1),6,.5);
 const quads=body.filter(q=>main.has(q[0]));
 // no face between the legs may lie folded back on its neighbour: smooth just those until none does
 {const E=new Map();quads.forEach((q,i)=>q.forEach((a,k)=>{const b=q[(k+1)%4],K=Math.min(a,b)*NB+Math.max(a,b);(E.get(K)||E.set(K,[]).get(K)).push(i)}));let left=0;
  for(let it=0;it<60;it++){const n=quads.map(q=>unit(cross(sub(pos[q[2]],pos[q[0]]),sub(pos[q[3]],pos[q[1]])).map(x=>x+1e-12))),bad=new Set();left=0;
   for(const e of E.values()){if(e.length<2||dot(n[e[0]],n[e[1]])>-.25)continue;const q=[...quads[e[0]],...quads[e[1]]],y=pos[q[0]][1],x=Math.abs(pos[q[0]][0]);if(!(y>.70&&y<.92&&x<.05))continue;left++;for(const i of q)if(!seam.has(i))bad.add(i)}
   if(!left)break;for(const i of[...bad])for(const j of nb[i])if(!seam.has(j))bad.add(j);const N=pos.slice();for(const i of bad){const m=[0,0,0];for(const a of nb[i])for(let c=0;c<3;c++)m[c]+=pos[a][c]/nb[i].size;N[i]=pos[i].map((x,c)=>mix(x,m[c],.5));if(Math.abs(V0[i][0])<.001)N[i][0]=0}pos=N}
  if(left)console.log('   folds left',left)}
 // the cage whose subdivision is this body
 const goal=pos;let cage=pos.slice();const fc=quads.map(q=>({q,kind:0}));for(let it=0;it<3;it++){const t=H.cc(cage,fc).pos;cage=cage.map((x,i)=>seam.has(i)?x:x.map((v,c)=>v+(goal[i][c]-t[i][c])*.9))}
 const rep={};for(const n in TAPE){const c=cut(pos,...TAPE[n]);rep[n]=c}
 return{before,drop,pos,cage,quads,seam,rep,P,s:[sL,sT]}};
// what moves with the arm spreads wider over the shoulder than the shape did when the arm came down
const LEG=W.map(w=>w[5]+w[6]+w[7]+w[8]);for(let it=0;it<20;it++){const N=LEG.slice();for(let i=0;i<NB;i++){if(!nb[i].size||Math.abs(V0[i][0])>1.6||LEG[i]>.999&&V0[i][1]<-3)continue;let m=0;for(const j of nb[i])m+=LEG[j]/nb[i].size;N[i]=mix(LEG[i],m,.5)}N.forEach((x,i)=>LEG[i]=x)}
const SOFT=W.map(w=>w[2]+w[3]+w[4]);for(let it=0;it<30;it++){const N=SOFT.slice();for(let i=0;i<NB;i++){if(!nb[i].size)continue;const near=V0[i][1]>3.6&&Math.abs(V0[i][0])<2.9?1:0;if(!near)continue;let m=0;for(const j of nb[i])m+=SOFT[j]/nb[i].size;N[i]=mix(SOFT[i],m,.5)}N.forEach((x,i)=>SOFT[i]=x)}
exports.write=function(who,r){const id=new Map(),vs=[];for(const q of r.quads)for(const i of q)if(!id.has(i)){id.set(i,vs.length);vs.push(i)}
 const o=['# '+who+': MakeHuman base body (CC0) fitted by tools/people_look/fit_body.js; x y z, share of the arm, share of the leg, which leg (0 at -x, 1 at +x); do not edit',vs.length+' '+r.quads.length];const w=(x,n)=>String(+x.toFixed(n));
 for(const i of vs)o.push([...r.cage[i].map(x=>w(x,5)),w(SOFT[i],3),w(LEG[i],3),w(sst(-.2,.2,V0[i][0]),3)].join(' '));for(const q of r.quads)o.push(q.map(i=>id.get(i)).join(' '));o.push(r.drop.length+' '+r.drop.join(' '));fs.writeFileSync(DIR+who+'.body',o.join('\n')+'\n')};
if(require.main===module){const a=process.argv.slice(2);for(const who of a.length?a:Object.keys(PEOPLE)){const r=exports.fit(who);console.log(who,'scales legs/trunk',r.s.map(x=>x.toFixed(4)).join(' '));for(const n in r.rep)console.log('  ',n.padEnd(8),'want',(r.P.girth[n]*100).toFixed(1),'is',(r.rep[n].girth*100).toFixed(1),'wide',(r.rep[n].wide*100).toFixed(1),'deep',(r.rep[n].deep*100).toFixed(1));console.log('   step at the neck, mm',(r.P.step*1000).toFixed(1),'seam',r.seam.size,'quads',r.quads.length);exports.write(who,r)}}
exports.F=F;exports.armOf=armOf;exports.legOf=legOf;exports.NB=NB;
// the faces of the head that stay, put into pos, for a picture of the whole
exports.headFaces=function(r,pos){const hr=H.fit(r.P.head||(r.P.f?'woman':'man')),d=new Set(r.drop),hc=H.cage(hr).pos;const q=H.faces.filter(f=>f.kind<3).filter((f,n)=>!d.has(n)).map(f=>f.q.map(a=>a[0]));for(const f of q)for(const i of f)pos[i]=[hc[i][0]/1000,hc[i][1]/1000+1.678,hc[i][2]/1000];return q};
