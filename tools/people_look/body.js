// node tools/people_look/body.js <out dir> name=<resident.mesh> ... : the whole figure in clay, part by part, and
// what can be counted: open edges, doubled and sliver triangles, normals against faces, density, left against right.
const fs=require('fs');const src=fs.readFileSync(__dirname+'/clay.js','utf8').split('const S=560')[0].replace('const out=process.argv[2];','');const m={};new Function('require','m',src+';m.render=render;m.png=png;m.load=load;')(require,m);
const out=process.argv[2];
for(const a of process.argv.slice(3)){const[nm,f]=a.split('='),L=m.load(f),[B,H]=L[0];
 const S=700,shots=[['whole',[[0,0,0,.92,0,.52],[-.8,0,0,.92,0,.52],[-1.5708,0,0,.92,0,.52],[-3.1416,0,0,.92,0,.52]]],
  ['torso',[[0,0,0,1.25,0,1.25],[-.8,0,0,1.25,0,1.25],[-1.5708,0,0,1.25,0,1.25],[-3.1416,0,0,1.25,0,1.25]]],
  ['legs',[[0,0,0,.72,0,1.05],[-.8,0,0,.72,0,1.05],[-1.5708,0,0,.72,0,1.05],[-3.1416,0,0,.72,0,1.05]]],
  ['feet',[[0,.3,0,.10,.02,2.6],[-.8,.2,0,.10,.02,2.6],[-1.5708,0,0,.10,.02,2.6],[0,-1.4,0,.05,.02,2.6]]],
  ['hand',[[-1.5708,0,.25,.82,.03,4.2],[1.5708,0,.25,.82,.03,4.2],[0,0,.25,.82,.03,4.2],[-.8,.4,.25,.82,.03,4.2]]],
  ['collar',[[0,.2,0,1.52,0,3],[-.8,.2,0,1.52,0,3],[0,1.1,0,1.52,0,3],[-3.1416,.3,0,1.52,0,3]]]];
 for(const[s,V]of shots){const W=S*V.length,big=new Uint8Array(W*S*3);V.forEach((v,i)=>{const im=m.render(s=='hand'||s=='feet'?[[B]]:[[H],[B]],v[0],v[1],v[2],v[3],v[4],v[5],S);for(let y=0;y<S;y++)big.set(im.subarray(y*S*3,(y+1)*S*3),(y*W+i*S)*3)});m.png(out+'/'+nm+'_'+s+'.png',W,S,big)}
 // welded topology per shade tag
 for(const[pn,P]of[['body',B],['head',H]]){const id=new Map(),w=new Uint32Array(P.n);for(let i=0;i<P.n;i++){const k=[0,1,2].map(c=>Math.round(P.p[i*3+c]*20000)).join();if(!id.has(k))id.set(k,id.size);w[i]=id.get(k)}
  const by={};const g=t=>by[t]=by[t]||{tris:0,sliver:0,flip:0,E:new Map(),area:0,seen:new Set(),dup:0};
  for(let t=0;t<P.ix.length;t+=3){const T=[P.ix[t],P.ix[t+1],P.ix[t+2]],o=g(P.tag[T[0]]);o.tris++;const q=T.map(i=>[0,1,2].map(c=>P.p[i*3+c]*1000)),u=q[1].map((x,c)=>x-q[0][c]),v=q[2].map((x,c)=>x-q[0][c]),r=[u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]],l=Math.hypot(...r);o.area+=l/2;const e=Math.max(Math.hypot(...u),Math.hypot(...v),Math.hypot(...u.map((x,c)=>x-v[c])));if(l<e*e*.02){o.sliver++;continue}let d=0;for(const i of T)d+=(r[0]*P.N[i*3]+r[1]*P.N[i*3+1]+r[2]*P.N[i*3+2])/l/3;if(d<.3)o.flip++;const W=T.map(i=>w[i]),k=W.slice().sort((a,b)=>a-b).join();if(o.seen.has(k))o.dup++;o.seen.add(k);for(let i=0;i<3;i++){const a=W[i],b=W[(i+1)%3],k=a<b?a*4e6+b:b*4e6+a;o.E.set(k,(o.E.get(k)||0)+1)}}
  for(const t in by){const o=by[t];let open=0,many=0;for(const n of o.E.values()){if(n==1)open++;if(n>2)many++}console.log(nm,pn,'tag',t,'tris',o.tris,'cm2',(o.area/100).toFixed(0),'tri/cm2',(o.tris/(o.area/100)).toFixed(1),'slivers',o.sliver,'normal off',o.flip,'doubled',o.dup,'open edges',open,'shared by >2',many)}}
 // silhouette left against right, widths up the figure
 const line=[];for(let y=.05;y<1.85;y+=.1){let l=0,r=0;for(let i=0;i<B.n;i++)if(Math.abs(B.p[i*3+1]-y)<.012){l=Math.min(l,B.p[i*3]);r=Math.max(r,B.p[i*3])}line.push(y.toFixed(2)+':'+(-l*1000).toFixed(0)+'/'+(r*1000).toFixed(0))}console.log(nm,'half widths mm',line.join(' '))}
