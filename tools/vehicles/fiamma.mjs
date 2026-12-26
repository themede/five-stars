// Connected islands of the pinned d2402e source. The original textures,
// lettering and decals are excluded. Displays are driven by the game.
const wheel=new Set([21,54,69,71,112,220,221,222,229,248,275,276,277,336,431,
  761,909,910,994,995,1052,1113,1114,1123]);
const doorTrim=new Set([42,43,157,158,170,171,192,193,206,208,218,219,282,283,293,
  313,425,426,427,429,1034,1035]);
const bolsters=new Set([195,196,223,224,227,228,304,305,371,372,397,398,399,400]);
const details=new Set([73,107,131,150,151,152,153,154,159,190,206,208,219,246,267,293,
  313,342,343,378,394,425,426,427,428,429,538,714,715,909,910,1036,1037]);
const carbon=new Set([14,27,29,53,54,56,57,64,65,69,71,75,76,84,85,86,87,98,99,100,157,158,
  166,170,171,249,291,298,299,321,327,335,763,1047]);
const vent=new Set([247,278,279,280,311,312,314,315,365,366,367,368]);
function finish(c) {
  if(c.mat===16)return "stitch";
  if(c.mat===22)return "alloy";
  if([112,431,761,1052].includes(c.id))return "rosso";
  if(c.mat===18)return "ivory";
  if(c.id===248||details.has(c.id))return "switch";
  if(vent.has(c.id))return "polymer";
  if(bolsters.has(c.id)||c.id===192||c.id===193)return "rosso";
  if(c.id===59||c.id===60)return "quilt";
  if(c.id===21)return "rim";
  if(carbon.has(c.id))return "carbon";
  return "hide";
}

export function fiammaCabin(s,parts,group,colors) {
  if(parts[21].mat!==10||parts[229].mat!==18||parts[414].mat!==18)
    throw Error("Fiamma interior revision changed");
  Object.assign(colors,{
    cab_hide:[.051,.048,.050],cab_rim:[.029,.027,.028],cab_carbon:[.032,.036,.042],
    cab_alloy:[.47,.51,.57],cab_polymer:[.022,.027,.033],cab_switch:[.009,.012,.016],
    cab_stitch:[.87,.037,.016],cab_rosso:[.40,.018,.023],cab_quilt:[.22,.009,.015],
    cab_ivory:[.68,.69,.72]
  });
  const [sx,sy,sz]=s.scale.map(x=>x*.001),sin=.258,cos=Math.sqrt(1-sin*sin);
  const smooth=v=>{const t=Math.max(0,Math.min(1,v));return t*t*(3-2*t);};
  const mix=(a,b,t)=>a+(b-a)*t;
  // Fit the post and glazing edges in body space, and the lower console,
  // seat rails and instrument binnacle in driver space. The native wheel
  // centre is (303,666,326) in the normalized source millimetres.
  function fit(x,y,z,c,door) {
    const ax=Math.abs(x);
    // The windscreen sweeps back nearly half a metre between centre
    // and pillars. Pin the upper shell and window rails to that contour.
    const sill=1050-425*Math.pow(Math.min(1,ax/605),2.2);
    const apron=c.id===14||c.id===75||c.id===76;
    const outer=door||apron?Math.max(smooth((ax-502)/110),
        smooth((ax-485)/100)*smooth((y-610)/108)):0;
    const edge=c.id===165?1:Math.max(outer,smooth((y-763)/196),
        c.id===18?smooth((z-568)/Math.max(205,sill-568)):0,
        apron?smooth((z-524)/(sill-524)):smooth((z-728)/336));
    const seat=smooth((310-z)/295);
    const lateral=(.19*s.spec[1]-303*sx)*Math.sign(x)*Math.min(1,ax/303)*smooth((569-ax)/190);
    const height=mix(.698+(y-690)*.00116,.170+(y-151)*.00112,smooth((475-y)/234));
    let longitudinal=mix(.36+(z-326)*.00086,.027+z*.00105,seat);
    // Fit the bolsters to the sloping engine partition. The centre of
    // each seat has deeper clearance than the inner shoulder wing.
    const back=!door&&z<0&&ax<565&&c.id!==64&&c.id!==65;
    if(back) {
      const shift=mix(.235,.180,smooth((ax-222)/64));
      longitudinal+=shift*smooth((y-228)/377)*smooth(-z/190);
    }
    // The original passenger airbag cover shares an island with both
    // A-pillars. Keep its substrate below the new full-width crash pad.
    let h=mix(height,s.spec[5]+(y-s.hub)*sy,edge);
    if(c.id===18&&y<748&&z>460)h=Math.min(h,.695+.00011*(z-460));
    const bodyBlend=back?edge*smooth((y-916)/75):edge;
    return [-(x*sx+lateral*(1-edge)),h,-mix(longitudinal,z*sz-s.origin,bodyBlend)];
  }
  for(const c of parts) {
    if(![10,16,17,18,22].includes(c.mat)||c.z< -600||c.z>950)continue;
    if([199,229,336,414,616,759,760,762,1038,1041,1055,1191].includes(c.id))continue;
    const moving=wheel.has(c.id)||(c.id>=1180&&c.id<=1190);
    const door=doorTrim.has(c.id)||(c.mat===18&&c.ax>542&&c.y<610);
    const material=finish(c);
    const role=moving?"steer":door?(c.x>0?"door_l":"door_r"):material==="alloy"?"metal":"inside";
    const g=group(role,"cab_"+material),used=new Map();
    for(const i of c.idx){
      if(!used.has(i)){
        used.set(i,g.pos.length/3);
        const j=i*3, x=c.pos[j],y=c.pos[j+1],z=c.pos[j+2];
        const nx=c.normal[j],ny=c.normal[j+1],nz=c.normal[j+2];
        if(moving) {
          // The steering animation reapplies the rake around its own hub.
          const scale=.185/174;
          g.pos.push((x-303)*scale,((y-666)*cos+(z-326)*sin)*scale,((z-326)*cos-(y-666)*sin)*scale);
          g.nr.push(nx,ny*cos+nz*sin,nz*cos-ny*sin);
        } else {
          const p=fit(x,y,z,c,door);
          g.pos.push(...p);
          // Inverse-transpose via cofactors of the local deformation.
          const a=fit(x+1,y,z,c,door),b=fit(x,y+1,z,c,door),d=fit(x,y,z+1,c,door);
          for(let k=0;k<3;k++){a[k]-=p[k];b[k]-=p[k];d[k]-=p[k];}
          const n=[0,1,2].map(k=>{
            const u=(k+1)%3,v=(k+2)%3;
            return nx*(b[u]*d[v]-b[v]*d[u])+ny*(d[u]*a[v]-d[v]*a[u])+nz*(a[u]*b[v]-a[v]*b[u]);
          });
          const length=Math.hypot(...n)||1;
          g.nr.push(...n.map(t=>t/length));
        }
      }
      g.idx.push(used.get(i));
    }
  }
}
