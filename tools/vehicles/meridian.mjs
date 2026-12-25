// Component IDs from the pinned d805be P1 GTR. The donor has one driver
// bucket and a strapped extinguisher in the other footwell. All interior
// pieces originally shared material 35, including the moving wheel.
const finishes=new Map([
  [19,"dash"],[26,"dash"],[27,"pad"],[28,"tub"],[29,"carbon"],[44,"liner"],
  [57,"carbon"],[97,"grip"],[98,"grip"],[68,"carbon"],[249,"tub"],
  [59,"bottle"],[245,"bracket"],[246,"bracket"],[146,"carbon"],[147,"carbon"],
  [160,"tub"],[161,"tub"],[326,"carbon"]
]);
const smooth=x=>{const t=Math.min(1,Math.max(x,0));return t*t*(3-2*t);};

export function meridianCabin(s,parts,group,colors) {
  Object.assign(colors,{
    cab_dash:[.068,.071,.079],cab_pad:[.074,.077,.083],cab_tub:[.043,.047,.055],
    cab_carbon:[.032,.036,.042],cab_grip:[.062,.058,.054],cab_liner:[.028,.030,.033],
    cab_bottle:[.67,.020,.006],cab_bracket:[.47,.51,.57]
  });
  const [sx,sy,sz]=s.scale.map(a=>.001*a);
  for(const [id,finish] of finishes) {
    const c=parts[id];
    if(c?.mat!==35)throw Error("Unexpected Meridian interior revision");
    const wheel=id===57||id===97||id===98,door=[146,147,160,161,326].includes(id);
    const seat=id===27||id===29;
    const g=group(wheel?"steer":door?(c.x>0?"door_l":"door_r"):"inside","cab_"+finish);
    const used=new Map();
    function position(x,y,z) {
      if(wheel) {
        // Level the source steering plate about the quick release. The
        // runtime applies steering lock and column inclination together.
        const sin=.262,cos=Math.sqrt(1-sin*sin),scale=.00169068;
        return [(x-346)*scale,((y-586)*cos+(z-509)*sin)*scale,((z-509)*cos-(y-586)*sin)*scale];
      }
      // Mirror the complete cockpit for the game's left-hand driving rig.
      // Keep the harness openings and high shoulder wings on the bucket.
      if(seat)return [-x*sx-.024,.252+(y-235)*.00112,-(.025+z*.001-.011*smooth((y-300)/480))];
      const h=s.spec[5]+(y-s.hub)*sy;
      if(id===28)return [-x*sx,h,-(z*sz+.022)];
      if(id===44||door)return [-x*sx,h,-(z*sz-s.origin)];
      // Compress the distance to the pedal box while keeping the outer
      // instrument panel registered to the curved windscreen cowl.
      const shift=.222*smooth((1190-z)/468)*(1-smooth((Math.abs(x)-542)/158));
      return [-x*sx,h,-(z*sz-s.origin-shift)];
    }
    for(const i of c.idx) {
      if(!used.has(i)) {
        used.set(i,g.pos.length/3);
        const j=3*i,x=c.pos[j],y=c.pos[j+1],z=c.pos[j+2];
        const nx=c.normal[j],ny=c.normal[j+1],nz=c.normal[j+2];
        const p=position(x,y,z);
        g.pos.push(...p);
        // Local inverse-transpose includes the changing depth at the
        // screen corners and the rake of the seat back.
        const a=position(x+1,y,z),b=position(x,y+1,z),d=position(x,y,z+1);
        for(let k=0;k<3;k++){a[k]-=p[k];b[k]-=p[k];d[k]-=p[k];}
        const n=[0,1,2].map(k=>{
          const u=(k+1)%3,v=(k+2)%3;
          return nx*(b[u]*d[v]-b[v]*d[u])+ny*(d[u]*a[v]-d[v]*a[u])+nz*(a[u]*b[v]-a[v]*b[u]);
        });
        const length=Math.hypot(...n)||1;
        g.nr.push(...n.map(x=>x/length));
      }
      g.idx.push(used.get(i));
    }
  }
}
