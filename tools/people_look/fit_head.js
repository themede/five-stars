// Fits the CC0 MakeHuman head to the four portraits and writes the cages that
// forge/lib/portrait/base.inl subdivides, paints and moves.
//   node tools/people_look/fit_head.js [out=<folder for clay pictures>] [man woman ped_man ped_woman]
// Everything here is in world millimetres round (0, 1678, 0). See docs/forge/HEAD.md.
const fs=require('fs'),{load,islands}=require('./mh.js');const M=load(__dirname+'/../../forge/lib/portrait/makehuman/base.obj');const {V}=M;
const PL=__dirname+'/../../forge/lib/portrait/';
const sst=(a,b,x)=>{const t=Math.min(1,Math.max(0,(x-a)/(b-a)));return t*t*(3-2*t)},mix=(a,b,t)=>a+(b-a)*t;
// ---- people: pictures' own numbers
const lids=(()=>{const s=fs.readFileSync(PL+'live.inl','utf8');const a=s.indexOf('EyeLines L[4]=');const b=s.indexOf('return L[',a);const e=s.slice(a,b).replace(/[^]*?=/,'').replace(/f\b/g,'').replace(/{/g,'[').replace(/}/g,']').replace(/;\s*$/,'');return eval(e)})();
const lipm=(()=>{const s=fs.readFileSync(PL+'live.inl','utf8');const a=s.indexOf('static const Line man=');const t=s.slice(a,s.indexOf(';',a)).replace('static const Line man=','[').replace('woman=','').replace(/f\b/g,'').replace(/{/g,'[').replace(/}/g,']')+']';return eval(t)})();
const arc=(p)=>p;
const P={
 man:{f:0,lead:1,eyes:[lids[0],lids[1]],lip:lipm[0],wings:[[552,805],[752,805]],outline:[[268,900],[272,960],[282,1010],[310,1060],[350,1110],[420,1165],[500,1210],[580,1236]],outR:[[1003,900],[995,960],[985,1010],[955,1060],[915,1110],[850,1162],[770,1205],[700,1232]],hair:2.5,
  cupid:[[620,926],[652,932],[682,925]],llip:[652,1021],menton:1237},
 woman:{f:1,lead:1,eyes:[lids[2],lids[3]],lip:lipm[1],wings:[[543,800],[726,800]],outline:[[283,900],[290,960],[305,1010],[330,1045],[390,1095],[450,1140],[520,1180],[600,1203]],outR:[[975,900],[963,970],[945,1020],[915,1065],[860,1113],[790,1158],[740,1184],[680,1201]],hair:0,
  cupid:[[605,918],[637,923],[668,917]],llip:[640,1033],menton:1205},
 ped_man:{f:0,lead:0,eyes:[{c:[[418,608],[480,571],[548,607],[478,618]]},{c:[[868,604],[790,570],[722,607],[795,617]]}],lip:[[515,939],[540,938],[580,937],[620,939],[645,940],[670,939],[710,937],[745,938],[772,938]],wings:[[550,795],[735,795]],outline:[[312,860],[318,920],[328,980],[345,1030],[385,1080],[440,1125],[510,1165],[580,1190]],outR:[[965,860],[960,930],[948,1000],[930,1040],[890,1085],[840,1125],[775,1163],[710,1188]],hair:1.5,
  cupid:[[618,900],[643,906],[670,900]],llip:[643,985],menton:1194},
 ped_woman:{f:1,lead:0,eyes:[{c:[[408,620],[480,587],[550,635],[478,644]]},{c:[[872,622],[800,587],[726,634],[798,643]]}],lip:[[512,967],[540,970],[580,970],[620,973],[643,974],[670,973],[710,970],[745,970],[775,967]],wings:[[556,825],[730,825]],outline:[[322,880],[335,940],[350,1000],[375,1045],[420,1095],[480,1140],[540,1172],[600,1190]],outR:[[942,880],[930,945],[917,1000],[890,1050],[845,1100],[790,1143],[745,1170],[690,1189]],hair:0,
  cupid:[[618,938],[642,943],[668,938]],llip:[643,1034],menton:1194}};
const st=f=>f?[.9,1.03,1.03]:[.95,1.085,1.085];
function off(p,px,py){const f=p.f;let x,y;if(p.lead){if(f){y=(573-py)/6.28;if(y<-62)y=-62-(py-962.36)/5.37}else{y=py<580?(580-py)/5.43:(580-py)/6.19;if(y<-62)y=-62-(py-963.78)/5.91}x=((f?630:643)+(f?5:6)*sst(0,-50,y)-px)/(f?5.51:5.42)}else{x=((f?638:636)-px)/(f?4.92:4.98);y=((f?619:594)-py)/(f?5.7:5.55)}const k=st(f);return[x*k[0],y*k[1]]}
const side=(f,u,v)=>{const k=st(f);return[((f?525:554)-v)/(f?4.96:5)*k[1],(u-(f?627:568))/(f?4.97:5.02)*k[2]]}; // y,z
const ballAt=(f,s)=>f?[29*s,1,70.2]:[30*s,.6,72.6];
// profile points u,v : glabella.. ; y may be overruled by the front picture
const prof=f=>f?{fore2:[1051,250],fore:[1091,360],glab:[1104,440],nas:[1096,525],bridge:[1131,590],tip:[1193,680],sub:[1118,745],ulip:[1136,800],sto:[1118,826],llip:[1126,862],ment:[1096,905],pog:[1102,965],menton:[1056,1021],throat:[846,1004],neck:[806,1080]}
 :{fore2:[1000,290],fore:[1040,420],glab:[1058,490],nas:[1042,548],bridge:[1085,630],tip:[1140,705],sub:[1078,765],ulip:[1088,828],sto:[1068,852],llip:[1076,885],ment:[1046,908],pog:[1076,985],menton:[1020,1080],throat:[815,1068],neck:[790,1130]};
// the same plates, point by point from under the lower lip to the collar: man, woman
const CHIN=[[[1046,908],[1060,918],[1079,935],[1085,955],[1090,980],[1091,1005],[1087,1035],[1077,1058],[1060,1076],[1035,1087],[1010,1091],[960,1089],[900,1083],[850,1077],[822,1078],[808,1105],[800,1150],[785,1190]],
 [[1096,905],[1099,925],[1101,945],[1102,965],[1096,985],[1085,1004],[1070,1016],[1050,1021],[1010,1021],[970,1019],[930,1013],[890,1003],[850,998],[830,1000],[815,1012],[800,1050],[786,1100],[775,1150]]];
const mv={fore2:5243,fore:3750,glab:237,nas:132,bridge:201,tip:5054,sub:343,ulip:466,sto:520,llip:495,lbot:491,ment:733,pog:5162,menton:780,throat:791,neck:809};
function solve(A,b){const n=A.length,m=b[0].length;for(let i=0;i<n;i++){let p=i;for(let r=i+1;r<n;r++)if(Math.abs(A[r][i])>Math.abs(A[p][i]))p=r;[A[i],A[p]]=[A[p],A[i]];[b[i],b[p]]=[b[p],b[i]];const d=A[i][i];for(let r=i+1;r<n;r++){const k=A[r][i]/d;if(!k)continue;for(let c=i;c<n;c++)A[r][c]-=k*A[i][c];for(let c=0;c<m;c++)b[r][c]-=k*b[i][c]}}const x=b.map(r=>r.slice());for(let i=n-1;i>=0;i--)for(let c=0;c<m;c++){let s=b[i][c];for(let k=i+1;k<n;k++)s-=A[i][k]*x[k][c];x[i][c]=s/A[i][i]}return x}
const D=(a,b)=>Math.hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2]);
function rbf(src,dst,lam){const n=src.length,A=[],b=[];for(let i=0;i<n;i++){A.push([...src.map((s,j)=>i==j?(lam?lam[i]:0):D(src[i],s)**3),1,...src[i]]);b.push(dst[i].slice())}for(let k=0;k<4;k++){A.push([...src.map(s=>k?s[k-1]:1),0,0,0,0]);b.push([0,0,0])}const w=solve(A,b);return p=>{const o=[0,0,0];for(let i=0;i<n;i++){const r=D(p,src[i])**3;for(let c=0;c<3;c++)o[c]+=w[i][c]*r}for(let c=0;c<3;c++)o[c]+=w[n][c]+w[n+1][c]*p[0]+w[n+2][c]*p[1]+w[n+3][c]*p[2];return o}}
function local(src,res,R){const W=r=>{const q=Math.max(0,1-r/R);return q**4*(4*r/R+1)};const n=src.length,A=src.map((a,i)=>src.map((b,j)=>W(D(a,b))+(i==j?1e-3:0))),w=solve(A,res.map(r=>r.slice()));return p=>{const o=[0,0,0];for(let i=0;i<n;i++){const k=W(D(p,src[i]));if(k)for(let c=0;c<3;c++)o[c]+=w[i][c]*k}return o}}
// ---- base topology
const isl=islands(M.F),lab={};M.F.forEach((q,i)=>{(lab[isl[i]]=lab[isl[i]]||[]).push(i)});
const main=isl[M.F.findIndex(q=>q.some(([i])=>i==5054))],bag=isl[M.F.findIndex(q=>q.some(([i])=>i==605))],neckI=isl[M.F.findIndex(q=>q.some(([i])=>i==858))];
const faces=[];M.F.forEach((q,i)=>{const near=q.every(([k])=>V[k][1]>5.3&&Math.abs(V[k][0])<1.6&&V[k][1]>5.0);if(!near)return;const k=isl[i];const kind=k==main?0:k==bag?1:k==neckI?2:3;if(kind==2&&!q.every(([k])=>V[k][1]>5.35&&Math.abs(V[k][0])<1.15))return;faces.push({q,kind})});
const vf=new Map();faces.forEach((f,i)=>f.q.forEach(([a])=>{if(!vf.has(a))vf.set(a,[]);vf.get(a).push(i)}));const used=[...vf.keys()];
function ringsFrom(seed,n){const R=[seed.slice()],seen=new Set(seed);for(let r=1;r<n;r++){const nx=[];for(const v of R[r-1])for(const f of vf.get(v))for(const[w]of faces[f].q)if(!seen.has(w)){seen.add(w);nx.push(w)}R.push(nx)}return R}
const eyeR=[1,-1].map(s=>{const e=used.filter(i=>Math.hypot(V[i][0]-.308*s,V[i][1]-7.284)<.2&&V[i][2]>.6&&V[i][2]<1.45);const z=Math.min(...e.map(i=>V[i][2]));return ringsFrom(e.filter(i=>V[i][2]<z+.01),22)});
exports.M=M;exports.faces=faces;exports.eyeR=eyeR;exports.vf=vf;exports.used=used;exports.P=P;exports.off=off;exports.side=side;exports.st=st;exports.ballAt=ballAt;exports.sst=sst;exports.mix=mix;
// lip seam: border between main island and mouth bag
const lipB=new Set();{const a=new Set(),b=new Set();faces.forEach(f=>f.q.forEach(([i])=>(f.kind==0?a:f.kind==1?b:new Set()).add(i)));for(const i of a)if(b.has(i))lipB.add(i)}
exports.lipB=[...lipB];
const curve=(pts,x)=>{const p=pts.slice().sort((a,b)=>a[0]-b[0]);if(x<=p[0][0])return p[0][1];for(let i=1;i<p.length;i++)if(x<=p[i][0]){const t=(x-p[i-1][0])/(p[i][0]-p[i-1][0]);return mix(p[i-1][1],p[i][1],t)}return p[p.length-1][1]};
function eyeCurves(p,k){const e=p.eyes[k];if(e.c){const[o,t,n,b]=e.c;const arcOf=(m)=>{const L=[];for(let i=0;i<=16;i++){const s=i/16,x=mix(o[0],n[0],s),base=mix(o[1],n[1],s),h=m[1]-mix(o[1],n[1],(m[0]-o[0])/(n[0]-o[0]));L.push([x,base+h*Math.pow(Math.sin(Math.PI*Math.pow(s,m===t?.93:1)),.72)])}return L};return{up:arcOf(t),lo:arcOf(b)}}return{up:e[0],lo:e[1]}}
const earR=[];faces.forEach(f=>f.kind==0&&f.q.forEach(([i,t])=>{const T=M.T[t];earR[i]=Math.min(Math.hypot(T[0]-.845,T[1]-.625),Math.hypot(T[0]-.845,T[1]-.343))}));
function earMap(s,e,ox,s0,E0,f){const a=[7.348,.483],b=[6.823,.577],c=[7.16,.344];const A=e.top,B=e.bot,C=e.back;const m=[[a[0]-b[0],a[1]-b[1]],[c[0]-b[0],c[1]-b[1]]],d=m[0][0]*m[1][1]-m[0][1]*m[1][0];
 return v=>{const y=v[1]-b[0],z=v[2]-b[1],p=(y*m[1][1]-z*m[1][0])/d,q=(z*m[0][0]-y*m[0][1])/d;return[s*(ox-(.879-v[0]*s)*92),B[0]+p*(A[0]-B[0])+q*(C[0]-B[0]),B[1]+p*(A[1]-B[1])+q*(C[1]-B[1])]}}
// middle line of the base from under the lower lip, round the chin, down the throat
const comp_=i=>sst(.03,.12,nearD[i]);
function chinChain(){const on=i=>Math.abs(V[i][0])<.003,out=[491];for(;;){const i=out[out.length-1];let b=-1,d=9;for(const g of vf.get(i)||[]){const Q=faces[g].q,k=Q.findIndex(a=>a[0]==i);for(const j of[Q[(k+1)%4][0],Q[(k+3)%4][0]])if(on(j)&&!out.includes(j)&&(out.length>1||V[j][1]<V[i][1])&&faces[g].kind!=1){const e=D(V[i],V[j]);if(e<d){d=e;b=j}}}if(b<0||V[b][1]<5.35)break;out.push(b)}return out}
exports.fit=function(who,opt={}){const p=P[who],f=p.f,k=st(f);const E0=ballAt(f,1);
 // similarity first
 const s0=E0[0]/30.8;const base=V.map(v=>[v[0]*100*s0,(v[1]-7.284)*100*s0+E0[1],(v[2]-1.25)*100*s0+E0[2]]);
 const EM=[];let src=[],dst=[],name=[];const add=(n,s,d)=>{src.push(s);dst.push(d);name.push(n)};
 const pr=prof(f),mid={};for(const n in pr){const[y,z]=side(f,...pr[n]);mid[n]=[0,y,z]}
 const front=(n,px,py)=>{mid[n][1]=off(p,px,py)[1]};
 front('sto',0,curve(p.lip,645));front('ulip',0,p.cupid[1][1]+(curve(p.lip,645)-p.cupid[1][1])*.55);front('llip',0,mix(curve(p.lip,645),p.llip[1],.55));front('menton',0,p.menton);
 const dy=mid.menton[1]-side(f,...pr.menton)[0];mid.menton[1]+=p.hair;mid.pog[1]=mix(mid.llip[1],mid.menton[1],.64);mid.ment[1]=mix(mid.llip[1],mid.menton[1],.32);mid.throat[1]=mid.menton[1]+(f?5:3);mid.throat[1]=Math.max(mid.throat[1],mid.menton[1]+2);mid.neck[1]=mid.throat[1]-28;mid.lbot=[0,off(p,0,p.llip[1])[1],mix(mid.llip[2],mid.ment[2],.38)];mid.ment[1]=mix(mid.lbot[1],mid.menton[1],.30);
 if(!p.lead){const wy=off(p,0,p.wings[0][1])[1];mid.sub[1]=wy-5;mid.tip[1]=wy+5}
 if(p.lead){const wy=off(p,0,p.wings[0][1])[1];mid.sub[1]=wy-6.5;mid.tip[1]=wy+4.5}
 for(const n in mid)add(n,base[mv[n]],mid[n]);
 // shoulders: hold the base where the collar hides it
 for(const[x,y,z]of[[1.1,5.7,.1],[-1.1,5.7,.1],[1.0,5.5,.7],[-1.0,5.5,.7],[1.0,5.6,-.35],[-1.0,5.6,-.35],[.45,6.1,.05],[-.45,6.1,.05],[.42,5.9,.55],[-.42,5.9,.55]]){let b=-1,d=9;for(const i of used){const q=Math.hypot(V[i][0]-x,V[i][1]-y,V[i][2]-z);if(q<d){d=q;b=i}}const w=Math.abs(x)<.6?(f?1.12:1.28):1;add('hold',base[b],[base[b][0]*w,base[b][1],base[b][2]+(mid.neck[2]-base[mv.neck][2])*.5])}
 // skull
 add('crown',base[881],[0,f?111:114,0]);add('bcr',base[879],[0,108,-40]);add('fcr',base[5554],[0,f?98:98,f?58:58]);add('back',base[5389],[0,14,f?-90:-93]);add('back2',base[969],[0,78,f?-76:-78]);add('nape',base[856],[0,f?-82:-80,f?-54:-61]);add('nape2',base[858],[0,-122,f?-57:-66]);
 for(const s of[1,-1]){const near=(x,y,z)=>{let b=-1,d=9;for(const i of used){const q=Math.hypot(V[i][0]-x*s,V[i][1]-y,V[i][2]-z);if(q<d){d=q;b=i}}return b};
  const w=f?71:75;add('par',base[near(.747,7.605,.358)],[s*w,34,-12]);add('par2',base[near(.707,7.978,.594)],[s*(w-3.5),70,-4]);
  const S=(u,v)=>side(f,u,v);let e=f?{top:S(516,490),bot:S(590,757),back:S(440,590),fr:S(606,600)}:{top:S(495,486),bot:S(555,772),back:S(397,600),fr:S(604,600)};const ox=f?81.5:84.5;
  const E=earMap(s,e,ox,s0,E0,f);EM.push(E);let c=0;for(const i of used)if(earR[i]!==undefined&&earR[i]<.024&&V[i][0]*s>0&&c++%9==0)add('ear',base[i],E(V[i]));
  // nose wing, corner of the jaw
  const wi=used.filter(i=>Math.hypot(V[i][0]*s-.170,V[i][1]-6.905)<.024).reduce((a,b)=>V[a][2]>V[b][2]?a:b);const wp=off(p,...p.wings[s>0?0:1]);add('wing',base[wi],[wp[0],wp[1],side(f,f?1090:1020,0)[1]]);}
 // lips: every border vertex by its share of the way between the corners
 {const xs=[...lipB].map(i=>V[i][0]),x0=Math.min(...xs),x1=Math.max(...xs);const A=off(p,p.lip[0][0],p.lip[0][1]),B=off(p,p.lip[p.lip.length-1][0],p.lip[p.lip.length-1][1]);const pts=p.lip.map(q=>off(p,...q));const cz=side(f,f?1031:985,0)[1];const c0=base[[...lipB].reduce((a,b)=>V[a][0]>V[b][0]?a:b)];
  for(const i of lipB){const t=(V[i][0]-x0)/(x1-x0);const e=Math.abs(2*t-1);const x=mix(Math.min(A[0],B[0]),Math.max(A[0],B[0]),t);const mids=mid.sto[2]-.4;add('seam',base[i],[x,curve(pts,x)+(base[i][1]-(6.61-7.284)*100*s0-E0[1])*.0,mix(mids,cz,Math.pow(e,2.2))])}
  // merge doubles: upper and lower lip meet, a hair apart
 }
 for(const [n,q]of p.cupid.entries()){const t=off(p,...q);const X=[.055,0,-.055][n];if(n==1)continue;let b=-1,d=9;for(const i of used){const r=Math.hypot(V[i][0]-X,V[i][1]-6.71,V[i][2]-1.60);if(r<d){d=r;b=i}}add('cupid',base[b],[t[0],t[1],mid.ulip[2]-.8])}
 // lids
 for(let s=0;s<2;s++){const C=eyeCurves(p,s),up=C.up.map(q=>off(p,...q)),lo=C.lo.map(q=>off(p,...q)),B=ballAt(f,s?-1:1),R=eyeR[s][11];const xs=R.map(i=>V[i][0]),x0=Math.min(...xs),x1=Math.max(...xs),X0=Math.min(...up.map(q=>q[0])),X1=Math.max(...up.map(q=>q[0]));const yc=R.reduce((a,i)=>a+V[i][1],0)/R.length;const corner=[x0,x1].map(x=>V[R.find(i=>V[i][0]==x)][1]);
  for(const i of R){const t=(V[i][0]-x0)/(x1-x0),x=mix(X0,X1,t),line=mix(corner[0],corner[1],t);const y=curve(V[i][1]>=line?up:lo,x);const r2=(x-B[0])**2+(y-B[1])**2,r=13.2;const inn=(B[0]-x)*Math.sign(B[0])>0;let zb=Math.sqrt(Math.max(0,r*r-r2)),lo_=inn?8.8:1.8,h=Math.min(1,Math.max(0,.5+.5*(zb-lo_)/1.5));let z=B[2]+mix(lo_,zb,h)+1.5*h*(1-h);add('lid',base[i],[x,y,z])}}
 // companions beside the middle: the curve across it stays the base's own
 for(const[n,d]of[['fore2',.22],['fore',.2],['glab',.13],['pog',.1],['menton',.12],['ment',.1],['tip',.05]]){const m=V[mv[n]];for(const s of[1,-1]){let b=-1,q=9;for(const i of used){const r=Math.hypot(V[i][0]-s*d,V[i][1]-m[1],(V[i][2]-m[2])*.6);if(r<q){q=r;b=i}}add('co',base[b],mid[n].map((x,c)=>x+(base[b][c]-base[mv[n]][c])))}}
 for(const s of[1,-1]){let b=-1,q=9;for(const i of used){const r=Math.hypot(V[i][0]-s*.125,V[i][1]-7.26,.5*(V[i][2]-1.42));if(r<q){q=r;b=i}}add('nside',base[b],[s*(f?11.5:12.5),mid.nas[1]-5.5,mix(mid.nas[2],E0[2]+8.8,.52)])}
 // the jaw's outline seen from the front, matched by length from the level of the mouth to the chin
 const ctr=[0,6.62],jawV=[];for(const s of[1,-1]){const pts=[];for(let k=0;k<=24;k++){const a=k/24*Math.PI/2,dx=Math.cos(a)*s,dy=-Math.sin(a);let b=-1,q=-9;for(const i of used){if(V[i][2]<.62||V[i][1]>6.75||V[i][1]<6.05||earR[i]<.03)continue;const r=V[i][0]*dx+(V[i][1]-ctr[1])*dy;if(r>q){q=r;b=i}}if(!pts.includes(b))pts.push(b)}
  let tr=(s>0?p.outline:p.outR).map(q=>off(p,...q)).map(q=>[q[0]-Math.sign(q[0])*p.hair,q[1]]);if(tr[0][0]*s<0)tr=(s>0?p.outR:p.outline).map(q=>off(p,...q)).map(q=>[q[0]-Math.sign(q[0])*p.hair,q[1]]);
  tr.push([0,mid.menton[1]]);const y0=mid.sto[1];const ty=[];for(let i=0;i<tr.length-1;i++){if(tr[i][1]>y0&&tr[i+1][1]<=y0){const t=(y0-tr[i][1])/(tr[i+1][1]-tr[i][1]);ty.push([mix(tr[i][0],tr[i+1][0],t),y0])}if(tr[i+1][1]<=y0)ty.push(tr[i+1])}
  const cum=P=>{const o=[0];for(let i=1;i<P.length;i++)o.push(o[i-1]+Math.hypot(P[i][0]-P[i-1][0],P[i][1]-P[i-1][1]));return o};const cb=cum(pts.map(i=>base[i])),ct=cum(ty);const at=t=>{const l=t*ct[ct.length-1];let i=0;while(i<ct.length-2&&ct[i+1]<l)i++;const q=(l-ct[i])/(ct[i+1]-ct[i]);return[mix(ty[i][0],ty[i+1][0],q),mix(ty[i][1],ty[i+1][1],q)]};
  pts.forEach((i,k)=>{const f=cb[k]/cb[cb.length-1];if(f>.86)return;const t=at(f);jawV.push([i,t]);add('out',base[i],[t[0],t[1],base[i][2]])})}
 // drop near coincident sources
 const clean=()=>{const S=[],T=[],N=[];src.forEach((a,i)=>{if(S.some(b=>D(a,b)<.35))return;S.push(a);T.push(dst[i]);N.push(name[i])});return[S,T,N]};
 let pos;const tri=[];faces.forEach(q=>{if(q.kind<3)tri.push(q.q.map(a=>a[0]))});
 const L=[...p.outline.map(q=>off(p,...q)),...p.outR.map(q=>off(p,...q))].map(q=>[q[0]-Math.sign(q[0])*p.hair,q[1]]);
 for(let it=0;it<7;it++){const[S,T,N]=clean();const dense=n=>n=='lid'||n=='seam';let kl=0;const co=S.map((_,i)=>dense(N[i])?(kl++%5==0):true);
  const cs=S.filter((_,i)=>co[i]),ct=T.filter((_,i)=>co[i]),cn=N.filter((_,i)=>co[i]);const g=rbf(cs,ct,cn.map(n=>(n=='out'?60:dense(n)?200:n=='ear'?150:mid[n]&&n!='tip'?250:40)));
  const fs_=S.filter((_,i)=>dense(N[i])),ft=T.filter((_,i)=>dense(N[i])),h=local(fs_,fs_.map((q,i)=>{const o=g(q);return ft[i].map((x,c)=>x-o[c])}),16);
  pos=[];for(const i of used){const a=g(base[i]),b=h(base[i]);pos[i]=a.map((x,c)=>x+b[c])}if(it==6)break;
  // slide the outline: the widest vertex near each traced height gets the traced x
  for(const[i]of jawV){const e=src.indexOf(base[i]);if(name[e]=='out')dst[e]=[dst[e][0],dst[e][1],mix(dst[e][2],pos[i][2],.7)]}}
 // sit the lids exactly: margin error handed on to the rings outside
 for(let s=0;s<2;s++){const B=ballAt(f,s?-1:1);for(let r=10;r>=7;r--)for(const i of eyeR[s][r]){let b=null,d=99;for(const j of eyeR[s][11]){const q=D(base[i],base[j]);if(q<d){d=q;b=j}}const m=pos[b];const dir=[m[0]-B[0],m[1]-B[1],m[2]-B[2]];const l=Math.hypot(...dir);const depth=[0,0,0,0,0,0,0,6,3.2,1.4,.0][r];const R=r==10?12.2:12.25;const c=[dir[0]/l*(r==10?1:1+.0*depth),dir[1]/l,dir[2]/l];const y=c[1]*R+Math.sign(c[1])*depth*.5,x=c[0]*R+Math.sign(c[0])*depth*.3;const zz=Math.sqrt(Math.max(1,R*R-x*x-y*y));pos[i]=[B[0]+x,B[1]+y,B[2]+zz-(r<10?.15*depth:0)]}}
 const NK=[[-187,50,74,-80],[-160,44,65,-73],[-141,42,62,-67],[-125,43,61,-63],[-113,48,61,-61]];
 for(const i of used){const[x,y,z]=pos[i];const Y=y/k[1],w=sst(-118,-146,Y);if(!w||!neckV.has(i))continue;let r=0;while(r<3&&Y>NK[r+1][0])r++;const t=Math.max(0,Math.min(1,(Y-NK[r][0])/(NK[r+1][0]-NK[r][0]))),v=c=>mix(NK[r][c],NK[r+1][c],t);
  const W=v(2)*k[0]*(f?.835:1),fr=(v(1)-(f?7.5:0))*k[2],bk=(v(3)-(f?11:0))*k[2],p0=-15*k[2];const zz=z-p0,rz=zz>0?fr-p0:p0-bk,l=Math.hypot(x/W,zz/rz)||1;pos[i]=[mix(x,x/l,w),y,mix(z,p0+zz/l,w)]}
 // the line from the lower lip round the chin to the throat, traced densely on the profile plate and
 // matched by length: landmarks alone leave a pointed chin, a hollow under it and a sunken throat
 {const TR=CHIN[f].map(q=>side(f,...q)),y0=side(f,...pr.llip)[0],y1=side(f,...pr.menton)[0],a0=mid.llip[1],a1=mid.menton[1];
  const T=[[mid.lbot[1],mid.lbot[2]],...TR.map(([y,z])=>[y>y1?a0+(y-y0)*(a1-a0)/(y1-y0):y+a1-y1,z])].filter((q,i)=>!i||q[0]<mid.lbot[1]-2);
  const chain=chinChain();const C=()=>chain.map(i=>[pos[i][1],pos[i][2]]);
  const cum=P=>{const o=[0];for(let i=1;i<P.length;i++)o.push(o[i-1]+Math.hypot(P[i][0]-P[i-1][0],P[i][1]-P[i-1][1]));return o};
  let last=99;for(let it=0;it<3;it++){const c=C();let n=c.findIndex((q,i)=>i>8&&q[0]<T[T.length-1][0]);if(n<0)n=c.length-1;const cc_=c.slice(0,n+1),ct=cum(T),cb=cum(cc_);
   const at=l=>{let i=0;while(i<ct.length-2&&ct[i+1]<l)i++;const q=(l-ct[i])/(ct[i+1]-ct[i]);return[mix(T[i][0],T[i+1][0],q),mix(T[i][1],T[i+1][1],q)]};
   // the chin's lowest point stays with the lowest point of the plate
   const low=P=>P.reduce((b,q,i)=>q[1]>P[0][1]-40&&q[0]<P[b][0]?i:b,0),lt=ct[low(T)],lb=cb[low(cc_)];
   const res=cc_.map((q,i)=>{const l=cb[i]<lb?cb[i]/lb*lt:lt+(cb[i]-lb)/(cb[n]-lb||1)*(ct[ct.length-1]-lt);const t=at(l);return[t[0]-q[0],t[1]-q[1]]});
   const worst=Math.max(...res.map(r=>Math.hypot(...r)));if(process.env.CHIN)console.log(who,it,'worst mm',worst.toFixed(1));if(worst>last)break;last=worst;
   const next=pos.slice();for(const i of used){const[x,y,z]=pos[i];if(y>T[0][0]+12||z<5)continue;let W=1e-3,dy=0,dz=0,near=1e9;cc_.forEach((q,j)=>{const d=((y-q[0])**2+(z-q[1])**2)/49;near=Math.min(near,d);const w=Math.exp(-d);W+=w;dy+=w*res[j][0];dz+=w*res[j][1]});
    const under=sst(-4,6,(mid.menton[1]+6)-y)*sst(75,55,z),wide=mix(17,30,under),k=Math.exp(-((x/wide)**2))*Math.exp(-Math.max(0,near-1)*.5)*sst(5,20,z)*comp_(i);next[i]=[x,y+dy/W*k,z+dz/W*k]}pos=next}}
 return{pos,name,src,dst,mid,p,L}};
function cc(pos,fc){const N=pos.length,out=pos.slice(),fp=fc.map(f=>[0,1,2].map(c=>(pos[f.q[0]][c]+pos[f.q[1]][c]+pos[f.q[2]][c]+pos[f.q[3]][c])/4)),E=new Map(),vfc=[],ve=[];
 fc.forEach((f,i)=>f.q.forEach((a,k)=>{const b=f.q[(k+1)%4],key=a<b?a*1e6+b:b*1e6+a;let e=E.get(key);if(!e){e={a,b,f:[]};E.set(key,e);(ve[a]=ve[a]||[]).push(e);(ve[b]=ve[b]||[]).push(e)}e.f.push(i);(vfc[a]=vfc[a]||[]).push(i)}));
 for(const e of E.values()){e.m=[0,1,2].map(c=>(pos[e.a][c]+pos[e.b][c])/2);e.i=out.length;out.push(e.f.length==2?e.m.map((x,c)=>(x*2+fp[e.f[0]][c]+fp[e.f[1]][c])/4):e.m)}
 for(let i=0;i<N;i++){if(!ve[i])continue;const n=ve[i].length,bd=ve[i].filter(e=>e.f.length!=2);if(bd.length){if(bd.length==2)out[i]=pos[i].map((x,c)=>x*.5+(bd[0].m[c]+bd[1].m[c])*.25);continue}
  out[i]=pos[i].map((x,c)=>{let F=0,R=0;for(const f of vfc[i])F+=fp[f][c];for(const e of ve[i])R+=e.m[c];return(F/n+2*R/n+(n-3)*x)/n})}
 const nf=[];fc.forEach((f,i)=>{const ci=out.length;out.push(fp[i]);const mid=f.q.map((a,k)=>{const b=f.q[(k+1)%4];return E.get(a<b?a*1e6+b:b*1e6+a).i});f.q.forEach((a,k)=>nf.push({q:[a,mid[k],ci,mid[(k+3)%4]],kind:f.kind}))});return{pos:out,faces:nf}}
exports.cc=cc;
const neckV=new Set();faces.forEach(f=>f.kind==2&&f.q.forEach(([i])=>neckV.add(i)));
const nearD=[];{const L=[...lipB,...eyeR[0][11],...eyeR[1][11]];for(const i of used){let d=9;for(const j of L)d=Math.min(d,Math.hypot(V[i][0]-V[j][0],V[i][1]-V[j][1],V[i][2]-V[j][2]));nearD[i]=d}}const comp=i=>.9*(1-sst(.04,.14,nearD[i]));
exports.cage=function(r){const fc=faces.filter(f=>f.kind<3).map(f=>({q:f.q.map(a=>a[0]),kind:f.kind}));let c=r.pos.slice();for(let k=0;k<3;k++){const t2=cc(c,fc).pos;c=c.map((x,i)=>x&&x.map((v,j)=>v+(r.pos[i][j]-t2[i][j])*comp(i)))}return{pos:c,faces:fc}};

// ---- upper or lower lip: whichever is nearer along the skin (1 upper, -1 lower)
function flood(seed,W=V,cap=.9){const d=new Map(),q=[...seed];seed.forEach(i=>d.set(i,0));while(q.length){q.sort((a,b)=>d.get(b)-d.get(a));const i=q.pop();if(d.get(i)>cap)continue;for(const f of vf.get(i))if(faces[f].kind<2){const Q=faces[f].q,k=Q.findIndex(a=>a[0]==i);for(const j of[Q[(k+1)%4][0],Q[(k+3)%4][0]]){const e=d.get(i)+D(W[i],W[j]);if(e<(d.has(j)?d.get(j):1e9)-1e-9){d.set(j,e);q.push(j)}}}}return d}
const dU=flood([466,520,605]),dL=flood([495,523,591]);const lipOf=i=>dU.has(i)&&dL.has(i)?(dL.get(i)-dU.get(i))/(dL.get(i)+dU.get(i)):0;
// ---- the unwrap: the base's own islands, stretched so that the face gets the texels
function unwrap(pos,kind){const F=faces.filter(f=>f.kind==kind),T=M.T,b=[[9,-9],[9,-9]];F.forEach(f=>f.q.forEach(([,t])=>[0,1].forEach(c=>{b[c][0]=Math.min(b[c][0],T[t][c]);b[c][1]=Math.max(b[c][1],T[t][c])})));
 const n=48,g=[0,1].map(()=>Array(n).fill(1)),at=(c,x)=>{const G=g[c],t=(x-b[c][0])/(b[c][1]-b[c][0])*n;let i=Math.min(n-1,Math.max(0,Math.floor(t))),s=0,a=0;for(let k=0;k<n;k++){s+=G[k];if(k<i)a+=G[k]}return(a+G[i]*(t-i))/s};
 const area=q=>{const u=[0,1,2].map(c=>q[2][c]-q[0][c]),w=[0,1,2].map(c=>q[3][c]-q[1][c]);return .5*Math.hypot(u[1]*w[2]-u[2]*w[1],u[2]*w[0]-u[0]*w[2],u[0]*w[1]-u[1]*w[0])},au=q=>.5*Math.abs((q[2][0]-q[0][0])*(q[3][1]-q[1][1])-(q[3][0]-q[1][0])*(q[2][1]-q[0][1]));
 const info=F.map(f=>{const P=f.q.map(a=>pos[a[0]]),m=[0,1,2].map(c=>P.reduce((s,p)=>s+p[c],0)/4),front=sst(35,70,m[2])*sst(75,45,m[1])*sst(-130,-112,m[1]),scalp=sst(20,70,m[1]+.4*(60-m[2]))*(1-front);return{f,a:area(P)*(1+2.6*front)*(1-.75*scalp),front}});
 if(kind==0)for(let it=0;it<12;it++)for(let c=0;c<2;c++){const A=Array(n).fill(1e-6),U=Array(n).fill(1e-9);for(const o of info){const q=o.f.q.map(([,t])=>[at(0,T[t][0]),at(1,T[t][1])]);const x=o.f.q.reduce((s,[,t])=>s+T[t][c],0)/4,i=Math.min(n-1,Math.floor((x-b[c][0])/(b[c][1]-b[c][0])*n));for(const[j,w]of[[i-1,.5],[i,1],[i+1,.5]])if(j>=0&&j<n){A[j]+=o.a*w;U[j]+=au(q)*w}}const r=A.map((a,i)=>U[i]<1e-8?1:a/U[i]),m=r.reduce((a,b)=>a+b)/n;g[c]=g[c].map((x,i)=>Math.min(6,Math.max(.12,x*Math.pow(r[i]/m,.35))))}
 let fr=0,al=0;for(const o of info){const a=au(o.f.q.map(([,t])=>[at(0,T[t][0]),at(1,T[t][1])]));al+=a;fr+=a*o.front}return{uv:t=>[at(0,T[t][0]),at(1,T[t][1])],front:fr,all:al}}
exports.write=function(who,r,path){const cg=exports.cage(r),k=st(r.p.f),keep=faces.filter(f=>f.kind<3&&f.q.some(([i])=>r.pos[i][1]>-186*k[1])),id=new Map(),vs=[];keep.forEach(f=>f.q.forEach(([i])=>{if(!id.has(i)){id.set(i,vs.length);vs.push(i)}}));
 const ring=new Map(),skin=[0,1].map(s=>flood(eyeR[s][11],r.pos,34));const lidOf=i=>ring.get(i)?0:Math.min(34,...skin.map(d=>d.has(i)?d.get(i):34));eyeR.forEach(R=>R.forEach((q,n)=>q.forEach(i=>{if(n<=10)ring.set(i,n<=9?1:.5)})));const U=[0,1,2].map(c=>unwrap(r.pos,c));const o=[];const w=x=>+x.toFixed(4);
 o.push('# '+who+': MakeHuman base head (CC0) fitted by tools/people_look/fit_head.js; do not edit');o.push(vs.length+' '+keep.length);
 for(const i of vs)o.push([...cg.pos[i].map(w),w(lipOf(i)),w(Math.min(1,earR[i]===undefined?1:earR[i])),ring.get(i)||0,w(lidOf(i))].join(' '));
 for(const f of keep)o.push([f.kind,...f.q.map(a=>id.get(a[0])),...f.q.flatMap(a=>U[f.kind].uv(a[1]).map(x=>+x.toFixed(5)))].join(' '));
 for(let s=0;s<2;s++){const C=eyeCurves(r.p,s);for(const L of[C.up,C.lo]){const q=L.map(a=>off(r.p,...a)).sort((a,b)=>a[0]-b[0]);o.push(q.length+' '+q.map(a=>a.map(w).join(' ')).join(' '))}}
 const q=r.p.lip.map(a=>off(r.p,...a)).sort((a,b)=>a[0]-b[0]);o.push(q.length+' '+q.map(a=>a.map(w).join(' ')).join(' '));o.push(r.mid.sto.map(w).join(' '));
 fs.writeFileSync(path,o.join('\n')+'\n');console.log(who,vs.length,'vertices',keep.length,'quads; the face takes',(100*U[0].front).toFixed(0)+'% of its sheet, filled',(100*U[0].all).toFixed(0)+'%')};
if(require.main===module){const a=process.argv.slice(2).filter(x=>!x.startsWith('out='));for(const who of a.length?a:Object.keys(P)){const r=exports.fit(who);exports.write(who,r,PL+'makehuman/'+who+'.cage')}}
