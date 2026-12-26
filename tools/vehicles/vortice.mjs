// Connected islands in the pinned b07aa4 donor. The source has geometry
// for even the switches and vent blades but no interior texture atlas.
const wheel = new Set([11,35,42,90,91,92,99,106,175,176,206,207,291,303,304,508,509,704,705,770,771,772,773,774,775]);
const doors = new Set([52,84,93,108,180,188,203,221,222,262,273,362,524]);
const binnacle = new Set([41,109,217,241,242,285,286,319,341,342,373]);
const mirrorParts = new Set([55,130,296,417]);
const metal = new Set([35,85,96,106,109,110,111,129,131,177,179,195,214,220,230,291,303,304,309,310,311,312,331]);
const finish = {
  cab_hide: [.044,.049,.059], cab_suede: [.074,.077,.083],
  cab_ink: [.009,.012,.016], cab_key: [.024,.028,.034],
  cab_trim: [.27,.30,.335], cab_alloy: [.49,.51,.54],
  cab_saffron: [.89,.246,.015], cab_thread: [1,.38,.028],
  cab_guard: [.74,.017,.006], cab_white: [.76,.81,.87],
  cab_mirror: [.39,.52,.63],
};
const sat = t => Math.max(0, Math.min(1,t));
const mix = (a,b,f) => a+(b-a)*f;

function material(c,x,y,z,ny,nz) {
  const {id,mat}=c;
  if (mat===26) return c.w>10 || c.h>10 ? "key" : "white";
  if (mat===24) return [206,207,217].includes(id) ? "alloy" : "trim";
  if (id===11) return "hide";
  if (id===55) return "ink";
  if (id===296) return "mirror";
  if (id===455 || id===325) return "guard";
  if (id===263 || id===178) return "guard";
  if ((id>=264 && id<=269) || (id>=631 && id<=636)) return "alloy";
  if ([370,371,384,385].includes(id) || (id>=465 && id<=474)) return "trim";
  if (id===291) return "ink";
  if (metal.has(id)) return [110,111,214].includes(id) ? "alloy" : "trim";
  if ([43,44,67,68].includes(id)) {
    const out=Math.abs(x-c.x);
    return out>127 ? "hide" : (id<60?nz>.45:ny>.45) ? "saffron" : "suede";
  }
  if ([76,77,32,102,103,23,52].includes(id)) return "suede";
  if ([84,93,175,176].includes(id)) return "saffron";
  if ([41,51,57,78,100,231,272,285,286,319,341,342,373].includes(id)) return "ink";
  if (id===24 || id===87 || id===97 || id===99 || id===53) return "key";
  if (c.w<45 && c.h<45 && c.l<45) return "key";
  return "hide";
}

export function vorticeCabin(s,parts,group,colors) {
  if (parts[11].mat!==23 || parts[11].x!==347 || parts[373].mat!==27) throw Error("Vortice cabin layout changed");
  Object.assign(colors,finish);
  const [sx,sy,sz]=s.scale;
  const sin=.295, cos=Math.sqrt(1-sin*sin);
  function emit(c,mirror) {
    const {pos:p,normal:n,idx:t,id}=c;
    const moving=wheel.has(id);
    const byFinish=new Map();
    for(let i=0;i<t.length;i+=3){
      const a=t[i]*3,b=t[i+1]*3,d=t[i+2]*3;
      const avg=(v,k)=>(v[a+k]+v[b+k]+v[d+k])/3;
      const x=avg(p,0), y=avg(p,1), z=avg(p,2);
      const mat=material(c,x,y,z,avg(n,1),avg(n,2));
      const role=moving ? "steer" : doors.has(id) ? (x*mirror>0?"door_l":"door_r") :
        mat==="mirror" ? "shell" : mat==="alloy" ? "metal" : "inside";
      if(!byFinish.has(mat)) byFinish.set(mat,{g:group(role,"cab_"+mat),indices:new Map()});
      const {g,indices}=byFinish.get(mat);
      for(let k=i;k<i+3;k++){
        const index=t[k], j=index*3;
        if(!indices.has(index)){
          indices.set(index,g.pos.length/3);
          const x=p[j]*mirror,y=p[j+1],z=p[j+2], nx=n[j]*mirror,ny=n[j+1],nz=n[j+2];
          if(moving) {
            // Wheel-local +Z points at the driver. Remove the source column
            // rake before the runtime applies the steering/hand IK transform.
            const h=y-692,f=z-359;
            g.pos.push((x-347)*.00104,(h*cos+f*sin)*.00104,(f*cos-h*sin)*.00104);
            g.nr.push(nx,ny*cos+nz*sin,nz*cos-ny*sin);
          } else {
            // Keep the headliner and sill on the outer shell. Centre the
            // instrument pod, bucket seats and column on the driving rig.
            const edge=sat((Math.abs(x)-540)/208);
            const roof=sat((y-830)/130), front=sat((z-750)/440);
            const fit=mirrorParts.has(id) ? 1 : Math.max(edge,roof,front);
            const w=mix(1.116,sx,edge), h=mix(1.1,sy,fit);
            const Y=mix(.708+(y-692)*.0011,s.spec[5]+(y-s.hub)*sy*.001,fit);
            const Z=mix(.46+(z-359)*sz*.001,z*sz*.001-s.origin,fit);
            if(binnacle.has(id)) g.pos.push(-x*w*.001,Y-.038,-Z+.022);
            else g.pos.push(-x*w*.001,Y,-Z);
            const length=Math.hypot(nx/w,ny/h,nz/sz)||1;
            g.nr.push(-nx/w/length,ny/h/length,-nz/sz/length);
          }
        }
        g.idx.push(indices.get(index));
      }
    }
  }
  for(const c of parts){
    if((c.mat<23 && c.id!==296) || c.mat===25) continue; // omit manufacturer's badges
    emit(c,1);
    if(c.id===52) emit(c,-1); // only the passenger door has a liner
  }

  // Wrap the 12 o'clock index around the exact cross-section of the rim.
  // A triangle-centre selection here gives a zigzag instead of a band.
  const rim=parts[11], band=group("steer","cab_thread");
  const crown=[...new Set(rim.idx)].filter(i=>
    Math.abs(rim.pos[3*i]-347)<1 && rim.pos[3*i+1]>810);
  const angle=i=>Math.atan2(rim.pos[3*i+2]-405,rim.pos[3*i+1]-840);
  crown.sort((a,b)=>angle(a)-angle(b));
  for(const i of crown){
    const j=3*i, ny=rim.normal[j+1], nz=rim.normal[j+2];
    const h=rim.pos[j+1]-692+ny*.68, f=rim.pos[j+2]-359+nz*.68;
    for(const x of [-.0065,.0065]){
      band.pos.push(x,(h*cos+f*sin)*.00104,(f*cos-h*sin)*.00104);
      band.nr.push(0,ny*cos+nz*sin,nz*cos-ny*sin);
    }
  }
  for(let i=0;i<crown.length;i++){
    const a=2*i,b=2*((i+1)%crown.length);
    band.idx.push(a,a+1,b,b,b+1,a+1);
  }
}
