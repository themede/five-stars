// The d316c7 donor groups its complete RHD cockpit under "Glass".
// Restore the selected islands only at driving distance. Coordinates
// below are source millimetres, with positive Z toward the bonnet.
const xyz = [0, 1, 2];
const clamp = x => Math.min(1, Math.max(0, x));
const smooth = x => clamp(x) ** 2 * (3 - 2 * clamp(x));
const unit = v => v.map(x => x / (Math.hypot(...v) || 1));

// One Loop pass on the bucket shells softens the bolsters while retaining
// the two harness openings. Weld UV splits before finding the neighbours.
function refine(c) {
  const shared = new Map(), ids = [], v = [], edges = new Map();
  for (const i of c.idx) {
    const p=Array.from(c.pos.slice(3*i,3*i+3));
    const key=p.map(x=>Math.round(x*100)).join();
    if (!shared.has(key)) {
      shared.set(key,v.length);
      v.push({ p, n:[0,0,0], near:new Set() });
    }
    const j=shared.get(key);
    for(const a of xyz)v[j].n[a]+=c.normal[i*3+a];
    ids.push(j);
  }
  for(const q of v)q.n=unit(q.n);
  const key=(a,b)=>Math.min(a,b)*v.length+Math.max(a,b);
  for(let i=0;i<ids.length;i+=3)for(const j of xyz) {
    const a=ids[i+j], b=ids[i+(j+1)%3], opposite=ids[i+(j+2)%3];
    v[a].near.add(b); v[b].near.add(a);
    const k=key(a,b);
    if(!edges.has(k))edges.set(k,{a,b,opposite:[]});
    edges.get(k).opposite.push(opposite);
  }
  const pos=[],normal=[],idx=[];
  const blend=(ids,weights,field)=>xyz.map(k=>ids.reduce((s,id,i)=>s+v[id][field][k]*weights[i],0));
  function vertex(ids,weights){
    pos.push(...blend(ids,weights,"p"));
    normal.push(...unit(blend(ids,weights,"n")));
    return pos.length/3-1;
  }
  v.forEach(({near},i)=>{
    const n=near.size;
    const w=n===3 ? 3/16 : 3/(8*n);
    vertex([i,...near],[1-n*w,...Array(n).fill(w)]);
  });
  for(const e of edges.values()){
    const {a,b,opposite}=e;
    e.id=opposite.length===2 ? vertex([a,b,...opposite],[.375,.375,.125,.125]) : vertex([a,b],[.5,.5]);
  }
  for(let i=0;i<ids.length;i+=3){
    const [a,b,d]=ids.slice(i,i+3);
    const [ab,bd,da]=[[a,b],[b,d],[d,a]].map(t=>edges.get(key(...t)).id);
    idx.push(a,ab,da, b,bd,ab, d,da,bd, ab,bd,da);
  }
  return {idx,pos,normal};
}

export function shidenCabin(s,parts,group,colors){
  Object.assign(colors,{
    cab_insert:[.104,.112,.131],cab_piping:[.61,.044,.030],
    cab_hide:[.052,.054,.062],cab_bucket:[.074,.077,.083],cab_lining:[.028,.031,.037],
    cab_leather:[.040,.042,.045],cab_metal:[.47,.51,.57],cab_dark:[.022,.027,.033],
    cab_satin:[.27,.30,.335],cab_red:[.40,.018,.023],cab_gloss:[.009,.012,.016]
  });
  const [sx,sy,sz]=s.scale.map(x=>x*.001);
  const base=(x,y,z)=>[-x*sx,s.spec[5]+(y-s.hub)*sy,s.origin-z*sz];
  const wheel=(x,y,z)=>[(x-368)*.000979,((y-780)*.942+(z-141)*.335)*.000979,
                                         ((z-141)*.942-(y-780)*.335)*.000979];
  const bucket=(x,y,z)=>{
    const d=Math.sign(x);
    const front=smooth((z+518)/367);
    return [-d*.368-(x-d*386)*.000939, .334+(y-319)*.000985, -(z+130+front*123)*.001];
  };
  // The original pod and centre vents are set back from the live dials
  // and controls. The screen below the vents is added in ShidenCabin.inl.
  const hood=(x,y,z)=>[-.36-(x-373)*.000804,.713+(y-853)*.001,.001*(-z-68)];
  const grille=(x,y,z)=>{
    const a=-x*.000775,b=(y-749)*.000763,d=(z-300-.72*(y-749))*.00072;
    const h=.951*b-.309*d,w=.309*b+.951*d;
    return [-.004+.945*a+.326*w,.733+h,-.376+.326*a-.945*w];
  };
  const stick=(x,y,z)=>[-x*.000899,(y-410)*.000688,(90-z)*.00084];
  for(const id of [6,9,11,12,17,20,24,26,27,28,...Array.from({length:26},(_,j)=>165+j)]) {
    if(parts[id]?.mat!==7)throw Error("Shiden cockpit island changed: "+id);
    const seat=id===11||id===12;
    const c=seat?refine(parts[id]):parts[id];
    const spinning=id===9||id===17;
    const f=spinning?wheel:seat||id===26||id===27?bucket:id===28?hood:id===24?stick:
            id===20||id>=165?grille:base;
    const role=spinning?"steer":id===24?"lever":"inside";
    const caches=new Map();
    // Transform normals with the inverse transpose. The body conversion
    // mirrors X and Z together; the moving parts use local right-handed axes.
    function put(i,finish) {
      const g=group(role,"cab_"+finish);
      if(!caches.has(g))caches.set(g,new Map());
      const used=caches.get(g);
      if(!used.has(i)){
        used.set(i,g.pos.length/3);
        const [x,y,z]=c.pos.slice(3*i,3*i+3);
        const p=f(x,y,z);
        const jac=[f(x+1,y,z),f(x,y+1,z),f(x,y,z+1)].map(v=>v.map((a,k)=>a-p[k]));
        const n=xyz.map(k=>jac.reduce((v,_,j)=>{
          const a=jac[(j+1)%3],b=jac[(j+2)%3],u=(k+1)%3,w=(k+2)%3;
          return v+c.normal[3*i+j]*(a[u]*b[w]-a[w]*b[u]);
        },0));
        g.pos.push(...p);g.nr.push(...unit(n));
      }
      g.idx.push(used.get(i));
    }
    // Split at the piping instead of quantising the inlay to whole
    // triangles. The front panel tapers just below the harness slots.
    function upholstery(ids) {
      const edge=i=>{
        const x=Math.abs(c.pos[3*i]),y=c.pos[3*i+1],z=c.pos[3*i+2];
        const d=x-386;
        const width=122-30*smooth((y-624)/177);
        return Math.min(width-Math.abs(d),804-y,y-299,z+677);
      };
      function cut(poly,limit) {
        const low=[],high=[];
        for(let j=0;j<poly.length;j++){
          const a=poly[j],b=poly[(j+1)%poly.length];
          const u=edge(a)-limit,v=edge(b)-limit;
          (u<0?low:high).push(a);
          if((u<0)===(v<0))continue;
          const t=u/(u-v),id=c.pos.length/3;
          for(const array of [c.pos,c.normal])for(const k of xyz)
            array.push(array[3*a+k]+t*(array[3*b+k]-array[3*a+k]));
          low.push(id);high.push(id);
        }
        return [low,high];
      }
      function emit(poly,finish){
        for(let k=2;k<poly.length;k++)for(const i of [poly[0],poly[k-1],poly[k]])put(i,finish);
      }
      const [bolster,centre]=cut(ids,0);
      emit(bolster,"bucket");
      const [edgeLine,pad]=cut(centre,3.6);
      emit(edgeLine,"piping");
      emit(pad,"insert");
    }
    for(let j=0;j<c.idx.length;j+=3){
      const ids=[c.idx[j],c.idx[j+1],c.idx[j+2]];
      const [x,y,z]=xyz.map(k=>ids.reduce((s,i)=>s+c.pos[3*i+k],0)/3);
      let finish="hide";
      if(id===6) {
        // Keep the headlining, rear shelf and tub. The panels below the
        // waist line on each door must follow the hinges independently.
        if(z>-600 && y<1010)continue;
        finish="lining";
      } else if(id===9)finish="leather";
      else if(id===17){
        if(wheel(x,y,z)[2]>.051)continue;
        finish=Math.hypot(x-368,y-780)<44?"gloss":"satin";
      } else if(id===20)finish=Math.abs(x)<110?"dark":"hide";
      else if(id===24)finish=y<450?"metal":y<478?"gloss":"leather";
      else if(id===26||id===27)finish="dark";
      else if(id>=165)finish="satin";
      else if(seat){upholstery(ids);continue;}
      for(const i of ids)put(i,finish);
    }
  }
}
