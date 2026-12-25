// Connected islands in the pinned c3be29 Stage 3. Mirror the right-hand
// cockpit about the transmission tunnel. In the GLB, forward is -Z.
const smooth=x=>{const t=Math.max(0,Math.min(1,x));return t*t*(3-2*t);};
const seatPieces=new Set([21,22,74,75,85,86,122,123,145,146,208,209,210,211,221,222,474,475,556,557,
  668,669,722,725,836,837,838,839]);
const seams=new Set([291,292,572,573,589,590,671,672,730,731,732,733,734,735,763,764,765,766,840,841,842,843]);
const trim=new Set([29,108,169,174,323,426,489,490,555,571,642,643,644,645,646,647,787,788]);
const vents=new Set([79,80,87,92,93,230,231,233,234,294]);
const switches=new Set([58,59,60,136,137,153,154,157,158,159,160,165,166,167,168,
  299,300,321,322,386,387,403,420,421,482,483,484,485,486,487,488,520,523,524,587,588,607,608,
  612,613,648,649,810,811,812,813]);
const doorSeams=new Set([542,543,560,561]);
const lining=new Set([1,16,17,185,186,284,285,472,473,936,937,26,90,97,98,238,239,330,331,463,464,540,541,553,554,558,559,609,610,611]);
const doorParts=new Set([16,17,185,186,284,285,472,473,936,937,...doorSeams,136,137,153,154,157,158,159,160,165,166,167,168,299,300,420,421,523,524,
  540,541,558,559,587,588,612,613,648,649]);
export function stallionCabin(s,parts,group,colors) {
  Object.assign(colors,{
    cab_hide:[.040,.041,.046],cab_pad:[.074,.077,.083],cab_grip:[.046,.046,.048],
    cab_perforated:[.060,.057,.056],cab_seam:[.56,.021,.016],cab_brush:[.47,.51,.57],
    cab_steel:[.27,.30,.335],cab_keys:[.009,.012,.016],cab_grille:[.022,.027,.033]
  });
  const [sx,sy,sz]=s.scale.map(x=>x*.001);
  const base=(x,y,z)=>[-x*sx,s.spec[5]+(y-s.hub)*sy,s.origin-z*sz];
  // Keep the glass returns fixed while bringing the central fascia and
  // shifter into the same coordinate frame as the game's grip points.
  function position(id,x,y,z) {
    if(id===90||id===554){
      const p=base(x,y,z);
      p[1]-=.046;p[2]-=.136;
      return p;
    }
    if(id===12){
      const a=.342,r=.001084,dy=y-807,dz=z-203;
      return [(x-336)*r,(Math.cos(a)*dy+Math.sin(a)*dz)*r,
              (Math.cos(a)*dz-Math.sin(a)*dy+16)*r];
    }
    if(seatPieces.has(id)||seams.has(id)) {
      const side=Math.sign(x);
      return [-side*.366-(x-side*337)*.00104,(y-18)*.00101,-z*.00104];
    }
    const p=base(x,y,z);
    // Keep the window ledge on the original skin and the front lip
    // behind the existing hinge line at source station 518.
    if(doorParts.has(id)) {
      if(z>380)p[2]+=Math.max(0,z-380)*sz*.36;
      return p;
    }
    const dash=trim.has(id)?1:smooth((z-180)/101)*smooth((691-z)/181)*
      smooth((673-Math.abs(x))/93)*smooth((1047-y)/118);
    // Sink the old blank cluster behind the live gauge cups. Keep
    // the passenger brow, upper cowl and the two centre vents intact.
    const recess=smooth((215-Math.abs(x-331))/55)*smooth((948-y)/80);
    const target=[-x*.001098,(y-35)*.001,-z*.001-.098*recess];
    return p.map((v,k)=>v+(target[k]-v)*dash);
  }
  for(const id of [12,32,...seatPieces,...seams,...trim,...doorSeams,...vents,...switches,...lining]) {
    const c=parts[id];
    const expected=doorSeams.has(id)?19:id===32?16:seams.has(id)?20:[85,86,463,464].includes(id)?13:23;
    if(c?.mat!==expected)throw Error("Stallion: unexpected cabin component "+id);
    const cache=new Map();
    function put(i,role,finish) {
      const g=group(role,"cab_"+finish);
      if(!cache.has(g))cache.set(g,new Map());
      const used=cache.get(g);
      if(!used.has(i)) {
        used.set(i,g.pos.length/3);
        const j=3*i,x=c.pos[j],y=c.pos[j+1],z=c.pos[j+2];
        const f=(a,b,d)=>position(id,a,b,d),p=f(x,y,z);
        g.pos.push(...p);
        // Transform the normal by the cofactor of the local Jacobian.
        // Both the steering rotation and the mirrored body preserve winding.
        const v=[f(x+1,y,z),f(x,y+1,z),f(x,y,z+1)].map(a=>a.map((b,k)=>b-p[k]));
        const n=[0,1,2].map(k=>{
          const u=(k+1)%3,w=(k+2)%3;
          return v.reduce((sum,_,i)=>{
            const a=v[(i+1)%3],b=v[(i+2)%3];
            return sum+c.normal[j+i]*(a[u]*b[w]-a[w]*b[u]);
          },0);
        });
        const length=Math.hypot(...n)||1;
        g.nr.push(...n.map(x=>x/length));
      }
      g.idx.push(used.get(i));
    }
    for(let j=0;j<c.idx.length;j+=3){
      const ids=[c.idx[j],c.idx[j+1],c.idx[j+2]];
      const [x,y,z]=[0,1,2].map(k=>ids.reduce((sum,i)=>sum+c.pos[3*i+k],0)/3);
      const ax=Math.abs(x);
      const door=doorParts.has(id)||(id===1&&ax>588&&z>-571&&z<381&&y>285&&y<882);
      const role=id===12?"steer":door?(x<0?"door_r":"door_l"):"inside";
      let finish="hide";
      if(id===12) {
        const radius=Math.hypot(x-336,.942*(y-807)+.335*(z-203));
        finish=radius>139?"grip":radius<70?"hide":y<785?"brush":"steel";
      } else if(id===32)finish="steel";
      else if(seams.has(id)||doorSeams.has(id))finish="seam";
      else if(expected===13)finish="perforated";
      else if(vents.has(id)||[321,322,136,137,484,485,486,487,488].includes(id))finish="brush";
      else if([165,168,26].includes(id))finish="grille";
      else if(id===426||switches.has(id))finish="keys";
      else if((id===1&&y>1005)||id===540||id===541)finish="pad";
      for(const i of ids)put(i,role,finish);
    }
  }
}
