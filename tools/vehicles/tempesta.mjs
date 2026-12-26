// The two window frames have a 59 mm inward extrusion across the quarter
// glass. Trim it to a 10 mm seal, leaving the outer edge on the glass.
export function tempestaFrames(parts) {
  for(const id of [175,176]) {
    const frame=parts[id], sign=Math.sign(frame.x);
    if(frame.idx.length!==208*3)throw Error("Tempesta frame revision changed");
    const indices=[...new Set(frame.idx.slice(154*3,202*3))];
    const src=frame.pos;
    frame.pos=src.slice();
    for(const i of indices) {
      const a=3*i;
      const other=indices.find(j=>Math.abs(src[3*j]-src[a]-58*sign)<1.5 &&
        Math.abs(src[3*j+1]-src[a+1]-11)<1.5 && Math.abs(src[3*j+2]-src[a+2])<.5);
      if(other===undefined)continue;
      for(let k=0;k<3;k++)frame.pos[a+k]+=.83*(src[3*other+k]-src[a+k]);
    }
  }
  // The original mirror inserts have split face normals across their
  // triangulation. A continuous plane avoids discontinuous reflections.
  for(const id of [296,297]) {
    const pane=parts[id];
    if(pane.mat!==7)throw Error("Tempesta mirror revision changed");
    pane.normal=pane.normal.slice();
    for(const i of pane.idx)pane.normal.set([-.47*Math.sign(pane.x),.025,-.882],3*i);
  }
}

// Connected components of the pinned Huracán donor. The steering rim and
// boss turn with the driver's hands. The column and shift paddles stay put.
export function tempestaCabin(s,parts,group,colors) {
  Object.assign(colors,{
    cab_hide:[.046,.048,.050],cab_dash:[.064,.065,.067],
    cab_rim:[.052,.054,.058],cab_boss:[.036,.039,.045],
    cab_abs:[.022,.027,.033],
    cab_floor:[.021,.023,.025]
  });
  const [sx,sy,sz]=s.scale.map(x=>x*.001);
  const sat=x=>Math.min(1,Math.max(0,x));
  const mix=(a,b,t)=>a+(b-a)*t;
  const sn=.42/Math.hypot(.42,.91),cs=.91/Math.hypot(.42,.91);
  const surfaces=new Map([[15,"hide"],[16,"floor"],[17,"dash"],[26,"hide"],
    [40,"rim"],[68,"boss"],[80,"abs"],[64,"abs"],[144,"abs"],[155,"abs"],[156,"abs"]]);
  for(const [id,finish] of surfaces) {
    const c=parts[id],wheel=id===40||id===68;
    if(c.mat!==(wheel||id===80?0:1))throw Error("Tempesta cabin revision changed");
    const maps=new Map();
    const {pos:P,normal:N,idx:I}=c;
    for(let k=0;k<I.length;k+=3) {
      const a=3*I[k],b=3*I[k+1],d=3*I[k+2];
      const mid=axis=>(P[a+axis]+P[b+axis]+P[d+axis])/3;
      const x=mid(0),y=mid(1),z=mid(2);
      let role=wheel?"steer":"inside",mat=finish;
      // The side bolsters, sill and carpet are a single continuous island.
      // Keep the inner skins on the same hinges as the exterior doors.
      if(id===16 && Math.abs(x)>600 && y>256 && z>s.door[0] && z<s.door[1]) {
        role=x>0?"door_l":"door_r";
        mat="hide";
      }
      if(id===17 && y<496)mat="abs";
      const g=group(role,"cab_"+mat);
      if(!maps.has(g)) maps.set(g,new Map());
      const ids=maps.get(g);
      for(let l=k;l<k+3;l++) {
        const i=I[l],j=3*i;
        if(!ids.has(i)){
          const x=P[j],y=P[j+1],z=P[j+2],nx=N[j],ny=N[j+1],nz=N[j+2];
          ids.set(i,g.pos.length/3);
          if(wheel) {
            // Unbake the column rake, as the game applies it at the hub.
            const r=.185/203;
            g.pos.push((x-368)*r,((y-746)*cs+(z-407)*sn)*r,((z-407)*cs-(y-746)*sn)*r);
            g.nr.push(nx,ny*cs+nz*sn,nz*cs-ny*sn);
          } else {
            // Mirror to left-hand drive. Fit the cowl and door edges to the
            // shell, while keeping the binnacle aligned with the wheel.
            const t=id===17?Math.max(sat((Math.abs(x)-555)/235),sat((z-805)/410)):
                    id===26||id===80?0:1;
            const Y=mix(.720+(y-746)*.001,s.spec[5]+(y-s.hub)*sy,t);
            const Z=mix(.420-407*sz,-s.origin,t)+z*sz;
            g.pos.push(-x*sx,Y,-Z);
            const u=-nx/sx,v=ny/mix(.001,sy,t),w=-nz/sz,n=Math.hypot(u,v,w)||1;
            g.nr.push(u/n,v/n,w/n);
          }
        }
        g.idx.push(ids.get(i));
      }
    }
  }
}
