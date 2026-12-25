// The source revisions in expansion.json are pinned by SHA-256. Mesh component
// IDs refer to the connected islands produced by read() in prepare-fleet.mjs.
import fs from "node:fs";
import {join} from "node:path";
export {vorticeCabin} from "./vortice.mjs";
import {fluxInterior} from "./flux.mjs";
export {fluxCabin} from "./flux.mjs";
export {tempestaCabin,tempestaFrames} from "./tempesta.mjs";
export {fiammaCabin} from "./fiamma.mjs";
export {meridianCabin} from "./meridian.mjs";
export {falkeCabin} from "./falke.mjs";
export {stallionCabin} from "./stallion.mjs";
export {shidenCabin} from "./shiden.mjs";
const {abs,max,min,hypot,round}=Math;
export const cars=JSON.parse(fs.readFileSync(new URL("./expansion.json",import.meta.url)));
for(const s of cars) {
  const [direction,width,hub,top,front,rear]=s.fit;
  const [length,w,h,mass,fw,r,tyre,clearance,cab]=s.spec;
  Object.assign(s,{dir:direction,width,hub,top,front,back:rear,dx:s.dx||0});
  // Longitudinal coordinates are relative to the centre of mass. A studio
  // floor under one of the originals extends well past both bumpers.
  const sz=length/(s.file==="luft75"?3.4:4.4);
  const wheelbase=(front-rear)*.001*sz;
  const origin=front*.001*sz-(1-fw)*wheelbase;
  const scale=[1000*w/width,1000*(h-r)/(top-hub),sz];
  Object.assign(s,{scale,origin,wheelbase});
  s.stations=[width*.30,...s.door,top*.928];
}
const side=x=>x<0?"_l":"_r";
const buckets = new Set([24,25,32,33,34,35,46,47,48,49,151,152,153,154,167,168,198,199,200,201]);
export function tempestaSeats(parts,group,colors) {
  // These islands share the body paint material, but are the complete
  // front seats. Keep the bolsters and head restraints on the seat rails.
  colors.cab_bolster=[.052,.060,.070];
  colors.cab_seat=[.074,.077,.083];
  colors.cab_harness=[.108,.30,.196];
  for(const id of buckets) {
    const c=parts[id], shift=c.x<0?-10:35;
    if(c.mat!==6) throw Error("Tempesta seat revision changed");
    const g=group("inside",id>=198?"cab_harness":[24,25,34,35].includes(id)?"cab_seat":"cab_bolster");
    const ids=new Map();
    for(const i of c.idx) {
      if(!ids.has(i)){
        ids.set(i,g.pos.length/3);
        const j=3*i;
        g.pos.push((c.pos[j]+shift)*.001,.315+(c.pos[j+1]-416)*.001,-.228-c.pos[j+2]*.001);
        g.nr.push(c.normal[j],c.normal[j+1],-c.normal[j+2]);
      }
      g.idx.push(ids.get(i));
    }
  }
}
export function discard(s,c) {
  // The aluminium controls used to be baked into the exterior as well.
  if(s.file==="fiamma" && (c.mat===22 || c.id===711 || c.id===712)) return true;
  if(s.file==="tempesta" && buckets.has(c.id)) return true;
  if(s.skip?.includes(c.id)||s.omit.includes(c.mat)) return true;
  // Remove tyres, rotors, lettering and brake assemblies, including small
  // disjoint pieces. The engine supplies articulated wheels and calipers.
  const dist=hypot(c.y-s.hub,min(abs(c.z-s.front),abs(c.z-s.back)));
  if(c.ax>s.width*.235 && c.w<s.width*.29 && dist+max(c.l,c.h)*.41 < s.hub*1.15) return true;
  if(s.file==="luft75" && (c.hi[1]>1060 || c.lo[1]<8 && c.w>1700))return true;
  if(s.file==="summit" && c.ax<634 && c.w<1210 && c.y>435 && abs(c.z)<887 && [0,5,9,10,11].includes(c.mat))return true;
  if(s.file==="falke" && c.ax<525 && abs(c.z)<495 && c.y<984 && c.y>294 && c.w<1040)return true;
  if(s.file==="flux" && (fluxInterior(c) || c.mat===46))return true;
  if(s.file==="luft75" && c.ax<185 && c.z>39 && c.z<408 && c.y>753 && c.w<343)return true;
  if(s.file==="vortice" && c.mat===21 && c.ax<700 && c.y>465)return true;
  if(s.file==="comet" && c.mat===1 && c.ax<140 && c.y>446 && c.w<160)return true;
  // Small embossed badges on the centreline and the detached lettering on
  // the engine cover. Textures, decals and original plates are never copied.
  if(c.ax<115 && abs(c.z)>s.front+330 && c.w<159 && c.h<114 && c.l<168 && c.y>390)return true;
  return false;
}
export function classify(s,c,x,y,z) {
  const id=c.id,m=c.mat,a=abs(x);
  // The rectangular sliding hatch uses the same glazing as the door.
  if(s.file==="meridian" && [67,102,308].includes(id))return ["side"+side(x),"glass"];
  if(s.file==="flux" && id===426) return ["shell","mirror"];
  if(s.glass.includes(id))return [id===s.glass[0]?"screen":"side"+side(x),"glass"];
  if(s.rear.includes(id))return ["rear","shade"];
  if(s.head.includes(id))return ["nose","smoke"];
  if(s.tail.includes(id))return ["tail","wine"];
  const [mx,my,mz]=s.mirrorAt;
  const mirror=mx && c.ax>mx-145 && c.l<427 && c.w<412 && c.h<240 && abs(c.y-my)<135 && abs(c.z-mz)<180;
  let mat=s.paint.includes(m)?"paint":s.chrome?.includes(m)?"chrome":s.alloy?.includes(m)?"alloy":
          s.wine?.includes(m)?"wine":s.amber?.includes(m)?"amber":"rubber";
  if(mirror) s.hasMirror=true;
  if(mirror) return ["mirror"+side(x),s.mirror?.includes(m)||c.l<55?"mirror":mat];
  // Preserve fixed quarter windows and the glass roof. On several donors
  // those are a separate material shared with the headlamp covers.
  if((s.file==="saetta" && m===15)||(s.file==="riviera" && m===9)||
     (s.file==="luft75" && m===7)||(s.file==="falke" && m===1)||
     (s.file==="comet" && m===9)||(s.file==="shiden" && m===1)||
     (s.file==="regent" && m===13)||(s.file==="flux" && [36,112,113].includes(id))||
     (s.file==="vector" && m===4)||(s.file==="summit" && [355,414,489,490].includes(id)))
    return ["fixed","shade"];
  // Some meshes include a solid seat or footwell in the same island as
  // the outer sill. Keep the skin but clear the volume of the game cockpit.
  if(s.file==="luft75" && id===45 && y<898 && a<500)return null;
  if(a<s.width*.30 && y>s.hub && y<s.top*.86 && abs(z)<635 &&
     ((s.file==="kairo"&&id===56)||(s.file==="arco"&&id===245)))return null;
  if(s.dark?.includes(id)) mat="rubber";
  if(s.file==="monarque"&&m===2)mat="paint";
  if(s.file==="fiamma"&&m===13)mat="smoke";
  if(s.file==="tempesta"&&[166,196].includes(id))return null;
  const front=z>0, end=front?s.front:-s.back;
  if(abs(z)>end+s.hub*.53 && y<s.hub*1.61)return [front?"nose":"tail",mat];
  if(abs(z)>end*.8 && a<s.width*.325 && y>s.hub*1.49) return [front?"hood":"boot",mat];
  return ["shell",mat];
}

// Optics are projected onto the *outer* surface of each housing rather
// than fitted as flat discs in front of the bumper. u runs from the grille
// towards the fender, v interpolates between the lower and upper seals.
export function equipment(s,parts,surface,lens) {
  const front=parts[s.head[0]],back=parts[s.tail[0]];
  const cool="ice",warm="warm";
  const blades=(line,count,a,b,y,dy,w,col)=>{
    for(let j=0;j<count;j++){
      const u=a+(b-a)*j/count;
      line(u,u+(b-a)*.72/count,t=>y+t*dy,w,col);
    }
  };
  const direct=(c,dir,mat)=>{
    // Full width light bars meet on the centreline. Split into left and
    // right halves so damage and brake intensity remain independent.
    const ids=c.idx;
    for(const sign of [-1,1]){
      const tris=[];
      for(let j=0;j<ids.length;j+=3){
        const t=ids.slice(j,j+3);
        if(t.every(i=>sign*c.pos[3*i]>=-1))tris.push(...t);
      }
      if(tris.length)lens({...c,idx:tris},.06,line=>line(.08,.94,()=>.56,.45,mat),dir,sign);
    }
  };
  if(s.file==="vector"){
    for(let sign of [-1,1]){
      surface("beam"+side(sign),"ice",28,2,(u,v)=>[sign*(20+680*u),833+v*19,2186-97*u,sign*.14,.5,1]);
      surface("stop"+side(sign),"red",22,1,(u,v)=>[sign*(2+711*u),1043+v*15,-2200,0,0,-1]);
    }
  } else {
    if(s.file==="comet"){
      // Chrome bezel, silvered bowl, fluted cover and warm centre of
      // each sealed beam. Seat both pairs in their open circular sockets.
      for(const k of [-1,1])for(const [x,y,z,r] of [[615,579,1841,75],[394,582,2002,64]]){
        for(const [inner,outer,color] of [[0,.27,"warm"],[.27,.68,"silver"],[.68,.83,"alloy"],[.83,.95,"chrome"],[.95,1.03,"black"]]){
          surface(outer<.83?"beam"+side(k):"nose",color,40,4,(u,v)=>{
            const a=2*Math.PI*u,f=inner+(outer-inner)*v;
            const dx=f*Math.cos(a),dy=f*Math.sin(a);
            return [k*(x+r*dx),y+r*dy,z+13*(1-f*f)-dx*5,
              k*(dx*.46+.08+.103*Math.cos(dx*34)),dy*.46,1];
          });
        }
      }
    }else lens(front,s.file==="fiamma"?.91:.48,(line,bulb,fluted)=>{
      switch(s.file) {
        case "vortice":
          line(.05,.88,t=>.72-.48*t,.082);
          line(.42,.93,t=>.50+.35*t,.077);
          bulb(.246,.365,.119,.237);break;
        case "arco":
          line(.049,.948,t=>.78-.075*t,.117);
          blades(line,4,.115,.89,.29,.13,.215,cool);break;
        case "cuneo":
          bulb(.27,.50,.196,.375,warm);bulb(.73,.50,.196,.375,warm);break;
        case "saetta":
          line(.071,.93,t=>.21-.053*t,.074);
          bulb(.32,.54,.144,.314);bulb(.684,.547,.123,.273,warm);break;
        case "tempesta":
          for(let u of [.11,.5]){
            line(u,u+.31,t=>.76-.55*t,.103);
            line(u+.17,u+.36,t=>.46+.34*t,.098);
          }break;
        case "riviera":
          blades(line,8,.05,.74,.46,.17,.53,warm);line(.75,.95,()=>.5,.65,"amber");break;
        case "fiamma":
          bulb(.25,.49,.147,.32);blades(line,8,.46,.949,.45,.151,.186,cool);break;
        case "meridian":
          line(.06,.92,t=>.18+.51*t*t*t,.093);bulb(.325,.58,.136,.219);
          bulb(.649,.565,.091,.184);break;
        case "monarque":
          for(let n=0;n<3;n++)bulb(.231+.26*n,.55,.106,.319);break;
        case "luft75":fluted();break;
        case "falke":line(.07,.89,t=>.78-.56*t**5,.098);bulb(.46,.43,.243,.234);break;
        case "stallion":
          blades(line,3,.126,.41,.31,.43,.17,cool);bulb(.69,.47,.171,.34);break;

        case "kairo":bulb(.347,.5,.194,.346,warm);line(.61,.933,()=>.48,.47,"amber");break;
        case "shiden":
          for(let n=0;n<3;n++)bulb(.22+.265*n,.51,.119,.34,n===2?warm:cool);break;
        case "sora":
          line(.069,.939,()=>.712,.156);line(.069,.625,()=>.35,.29,warm);break;
        case "regent":
          line(.045,.95,()=>.777,.116);blades(line,4,.132,.826,.375,0,.30,cool);break;
        case "flux":
          for(const t of [.21,.73])for(const h of [.317,.717])line(t-.103,t+.12,()=>h,.11);break;
        case "summit":
          line(.059,.939,t=>.77-.15*t,.093);bulb(.36,.369,.143,.203);bulb(.724,.36,.13,.2);break;
      }
    });
    const red="red";
    if(s.file==="sora"||s.file==="meridian")direct(back,-1,red);
    else {
      const lamps=s.tail.map(i=>parts[i]).filter(c=>c.x>0 || c.ax<30);
      for(const c of lamps) {
        lens(c,.32,line=>{
          if(["monarque","fiamma"].includes(s.file)){
            for(const k of [-1,1])line(.071,.929,t=>.5+k*.334*Math.sqrt(4*t*(1-t)),.115,red);
          }else if(s.file==="vortice"){
            for(let u of [.06,.35,.64]){
              line(u,u+.26,t=>.79-.55*t,.135,red);
              line(u+.12,u+.26,t=>.54+.24*t,.131,red);
            }
          }else if(s.file==="comet"||s.file==="stallion"){
            line(.249,.741,()=>.51,.77,red);
          }else{
            line(.069,.931,t=>.675-.071*t,.16,red);
            line(.1,.91,t=>.29+.028*t,.117,s.file==="riviera"&&c.ax>660?"amber":red);
          }
        },-1);
      }
    }
  }
  if(s.file==="falke") {
    for(const k of [-1,1]) {
      surface("beam"+side(k),"ice",32,2,(u,v)=>{
        const x=558+181*u;
        return [k*x,615+72*u+10*v,1968-99*u-66*u*u,k*.6,.41,1];
      });
    }
    // Continue the vertical grille through the removed badge socket.
    for(let i=-3;i<=3;i++)surface("nose","alloy",10,3,(u,v)=>{
      const a=u*2*Math.PI;
      return [29*i+6*Math.sin(a),373+218*v,2178-abs(i)*1.4+8*Math.cos(a),Math.sin(a),0,Math.cos(a)];
    });
  }
  if(s.file==="vector"){
    // Pickup bed cover, rolled longitudinal ribs, full-width intake and
    // stepped rocker extrusions below the cutouts of both doors.
    for(let i=-11;i<=11;i++)surface("boot","rubber",14,10,(u,v)=>{
      const a=2*Math.PI*u;
      return [i*49+7*Math.cos(a),1114-134*v+6*Math.sin(a),-865-v*1220,Math.cos(a),Math.sin(a),-.11];
    });
    for(let i=0;i<5;i++)surface("nose","black",36,3,(u,v)=>{
      const x=(2*u-1)*496;
      return [x,410+i*20+v*10,2195-.124*abs(x)-3*v,.124*Math.sign(x),v-.43,1];
    });
    for(let sign of [-1,1])for(let i=0;i<3;i++)surface("shell",i?"rubber":"alloy",12,10,(u,v)=>{
      const a=2*Math.PI*u;
      return [sign*(719+10*Math.cos(a)),331+i*20+9*Math.sin(a),-916+v*1940,sign*Math.cos(a),Math.sin(a),0];
    });
  }
  if(!s.rear.length) {
    // A mid-engine partition behind the seats, beneath the actual louvres.
    surface("rear","shade",24,6,(u,v)=>[(u-.5)*s.width*.465,s.top*(.705+.209*v),
      s.door[0]-143+45*v,0,.16,-1]);
  }
  if(!s.hasMirror) for(const k of [-1,1]) {
    const [mx,my,mz]=s.mirrorAt.length?s.mirrorAt:[782,1093,847];
    surface("mirror"+side(k),"rubber",12,2,(u,v)=>{
      const a=u*Math.PI*2;
      return [k*(mx-147+77*v),my-52+16*Math.sin(a)+52*v,mz+22*Math.cos(a),0,Math.sin(a),Math.cos(a)];
    });
    for(const dir of [-1,1])surface("mirror"+side(k),dir<0?"mirror":"rubber",20,8,(u,v)=>{
      const a=u*Math.PI*2,t=v*Math.PI*.5;
      return [k*(mx+114*Math.cos(a)*Math.cos(t)),my+47*Math.sin(a)*Math.cos(t),
        mz+(dir<0?-19:102)*Math.sin(t),k*Math.cos(a)*Math.cos(t),Math.sin(a)*Math.cos(t),dir*Math.sin(t)];
    });
  }
}

// Finish both LODs in the same vehicle space. The Y origin is the road.
// Normals use the inverse transpose so highlights follow stretched panels.
export function fitBody(s,chunks){
  const [sx,sy,sz]=s.scale, r=s.spec[5];
  s.tris=0;
  for(const g of chunks.values()){
    const {pos:p,nr:n}=g;
    for(let j=0;j<p.length;j+=3){
      p[j]*=sx;
      p[j+1]=r+(p[j+1]-s.hub*.001)*sy;
      p[j+2]=p[j+2]*sz+s.origin;
      const x=n[j]/sx,y=n[j+1]/sy,z=n[j+2]/sz;
      const l=(hypot(x,y,z)||1)*(s.flip && !["glass","shade","ice","red","blue","silver"].includes(g.mat) ? -1 : 1);
      n[j]=x/l;n[j+1]=y/l;n[j+2]=z/l;
    }
    s.tris+=g.idx.length/3;
  }
  const mount=role=>{
    let points=[];
    for(const g of chunks.values())if(g.role===role){
      for(let i=0;i<g.pos.length;i+=3)points.push([g.pos[i],g.pos[i+1],-g.pos[i+2]]);
    }
    if(!points.length)throw Error(s.file+" missing "+role);
    const center=[0,1,2].map(i=>points.reduce((a,v)=>a+v[i],0)/points.length);
    const d=p=>hypot(...p.map((x,i)=>x-center[i]));
    return points.reduce((a,b)=>d(a)<d(b)?a:b);
  };
  s.mounts=[mount("beam_r"),mount("stop_r")];
}
export function budget(s,traffic,guide,ext){
  if(!traffic)return min(1,132000/s.tris);
  return min(.24,13600/s.tris)*(guide?.84:ext?1.23:.75);
}
export function catalog(dst){
  const rows=[];
  const f=x=>x.toFixed(5).replace(/0+$/,"")+"f";
  for(const s of cars){
    const [length,width,h,mass,fw,r,tyre,clearance,cab]=s.spec;
    const [power,split,spokes,rim,blade,twist,fork,hex]=s.drive;
    const paint=hex.match(/../g).map(v=>Math.pow(parseInt(v,16)/255,2.2));
    const dims=[length,width,h,mass,fw,s.wheelbase,r,tyre,clearance,cab,power,split].map(f);
    const vectors=[paint,...s.mounts].map(p=>"{"+p.map(f).join(",")+"}");
    rows.push('    {CarKind::'+s.name+',CarKind::'+s.base+',"'+s.name+'","'+s.file+'",\n        '+dims.join(",")+
      ',\n        '+[spokes,...[rim,blade,twist].map(f),!!fork,...vectors].join(",")+'},');
  }
  fs.writeFileSync(join(dst,"FleetData.inl"),"// Generated by tools/vehicles/prepare-fleet.mjs --expansion. Keep enum order.\n"+rows.join("\n")+"\n");
}
