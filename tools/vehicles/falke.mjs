// 2c21b9: use the seat shells with their matching pad islands. The
// steering column in this donor is on the right, so the moving wheel,
// driver instruments and their cowling are fitted on the left at runtime.
export function falkeCabin(s,parts,group,colors) {
  Object.assign(colors,{
    cab_seat:[.074,.077,.083], cab_hide:[.046,.050,.059],
    cab_carbon:[.032,.036,.042], cab_alloy:[.47,.51,.57],
    cab_louver:[.022,.027,.033], cab_key:[.009,.012,.016]
  });
  function copy(id,material,finish,scale,origin,anchor) {
    const c=parts[id];
    if(c?.mat!==material)throw Error("Unexpected Falke interior island "+id);
    const target=group("inside","cab_"+finish),used=new Map();
    for(const i of c.idx) {
      if(!used.has(i)){
        used.set(i,target.pos.length/3);
        const n=scale.map((v,k)=>c.normal[i*3+k]/v);
        const length=Math.hypot(...n)||1;
        for(let k=0;k<3;k++) {
          // glTF's forward axis is reversed by the game loader.
          const sign=k===2?-1:1;
          target.pos.push(sign*(anchor[k]+(c.pos[i*3+k]-origin[k])*scale[k]));
          target.nr.push(sign*n[k]/length);
        }
      }
      target.idx.push(used.get(i));
    }
  }
  // The game rig seats the hips further forward than the source. Keep
  // the whole cushion seam locked to the bolsters through the same fit.
  for(const side of [-1,1]) {
    const fit=[[.000795,.00104,.00099],[434*side,316,-403],[.376*side,.327,s.spec[8]-.028]];
    copy(side<0?8:9,7,"hide",...fit);
    copy(side<0?24:25,6,"seat",...fit);
  }
  // Four ball vents and their horizontal vanes, with the complete V8
  // switch bank, rotary controller and heel of the touchpad below them.
  const vents=[[.00125,.00125,.00125],[0,721,87],[0,.712,.207]];
  for(let i=12;i<=15;i++)copy(i,8,"alloy",...vents);
  for(let i=85;i<=96;i++)copy(i,2,"louver",...vents);
  const tunnel=[[.00117,.00110,.00120],[3,658,50],[0,.660,.166]];
  copy(43,2,"carbon",...tunnel);
  for(let i=64;i<=73;i++)copy(i,8,"alloy",...tunnel);
  copy(83,8,"alloy",...tunnel);
  for(let i=155;i<=163;i++)copy(i,2,"key",...tunnel);
  for(const i of [191,205,293])copy(i,2,"key",...tunnel);
}
