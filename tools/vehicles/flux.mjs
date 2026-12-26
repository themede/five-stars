// The 875072 donor separates its leather panels, stitching, plastics and
// displays. The buttons on the three spokes move with the wheel, while the
// column, stalks and curved display remain attached to the instrument panel.
const rim = new Set([21,46,47,48,61,86,93,94,104,105,126,146,149,170,173,234,260,261,
    265,266,282,283,363,492,516,579,580,581,582,782,827,828,1068]);
const dash = new Set([29,92,100,281,329,338,339,955,956,1002]);
const leather = new Set([9,10,11,12,13,14,16,17,18,28,29,30,31,32,33,34]);
const finishes = {
  cab_graphite:[.045,.05,.062], cab_red:[.40,.018,.023], cab_wine:[.22,.009,.015],
  cab_seam:[.88,.042,.033], cab_ivory:[.72,.64,.56], cab_glass:[.005,.009,.014],
  cab_grip:[.021,.024,.028], cab_aluminium:[.47,.51,.57], cab_plastic:[.089,.095,.105],
  cab_switch:[.18,.19,.21],
};
export function fluxInterior(c) {
  if (rim.has(c.id) || dash.has(c.id) || leather.has(c.mat)) return true;
  if ([32,33,321,322,396,746,747,1204].includes(c.id)) return true; // seat bases and cup holders
  if (c.mat===15 || c.mat===46) return false; // original lettering
  if (c.ax>565 && c.ax<708 && c.y<862 && c.y>335 && c.z>-75 && c.z<700 &&
      [0,3,19,20].includes(c.mat)) return true;
  if (c.ax<464 && c.z>164 && c.z<786 && c.y>377 && c.y<942 && c.w<915) return true;
  return c.ax<625 && c.z>370 && c.z<710 && c.y>600 && c.y<847 && c.w<400 &&
    [0,5,19,20].includes(c.mat);
}
function finish(c) {
  switch(c.mat) {
    case 0: return "aluminium";
    case 5: case 34: case 20: return "glass";
    case 3: case 10: case 14: case 13: return "grip";
    case 11: case 12: return "switch";
    case 17: case 18: return "ivory";
    case 30: case 31: return "red";
    case 29: return "wine";
    case 33: return "seam";
    case 19: return "grip";
    case 9: case 28: case 32: return "graphite";
    default: return "plastic";
  }
}
export function fluxCabin(s,parts,group,colors) {
  if(parts[21].mat!==32 || parts[1002].mat!==34) throw Error("Flux cabin layout changed");
  Object.assign(colors,finishes);
  const [sx,sy,sz]=s.scale, sin=.31,cos=Math.sqrt(1-sin*sin);
  const sat=t=>Math.min(1,Math.max(0,t));
  for (const c of parts) {
    if(!fluxInterior(c) || s.skip.includes(c.id)) continue;
    const moving=rim.has(c.id);
    const door=c.ax>570 && c.z>40 && c.z<494 && c.y<850 && c.l<850 && c.w<176;
    const material=finish(c);
    const role=moving?"steer":door?(c.x>0?"door_l":"door_r"):material==="aluminium"?"metal":"inside";
    const g=group(role,"cab_"+material), used=new Map();
    for(const i of c.idx){
      if(!used.has(i)){
        used.set(i,g.pos.length/3);
        const j=i*3, x=c.pos[j],y=c.pos[j+1],z=c.pos[j+2];
        const nx=c.normal[j],ny=c.normal[j+1],nz=c.normal[j+2];
        if(moving){
          // Centre on the spindle, not the slightly lower horn pad.
          const h=y-779,f=z-348;
          g.pos.push((x-329)*.00105,(h*cos+f*sin)*.00105,(f*cos-h*sin)*.00105);
          g.nr.push(nx,ny*cos+nz*sin,nz*cos-ny*sin);
        }else{
          // Retain the curvature of the 427 mm instrument glass. Fit the
          // pillar and rear-seat endpoints back to the outer body.
          const t=dash.has(c.id)?0:Math.max(sat((Math.abs(x)-535)/176),sat((z-705)/348),
            sat((y-910)/228),sat((100-z)/365),sat((560-y)/289));
          const h=1.10+(sy-1.10)*t;
          const Y=(.704+(y-772)*.00110)*(1-t)+(s.spec[5]+(y-s.hub)*sy*.001)*t;
          const Z=(.34+(z-345)*sz*.001)*(1-t)+(z*sz*.001-s.origin)*t;
          g.pos.push(-x*sx*.001,Y,-Z);
          const length=Math.hypot(nx/sx,ny/h,nz/sz)||1;
          g.nr.push(-nx/sx/length,ny/h/length,-nz/sz/length);
        }
      }
      g.idx.push(used.get(i));
    }
  }
}
