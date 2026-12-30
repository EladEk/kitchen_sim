import * as T from 'three';
import {writeFile} from 'node:fs/promises';
import {join} from 'node:path';
import {bakeScene} from './lighting.mjs';

export const stride=48;
export const ue = v => [-v.z*100,v.x*100,v.y*100];
const direction = v => [-v.z,v.x,v.y];
const identity = new T.Matrix4();
function pose(matrix) {
  const p=new T.Vector3(),q=new T.Quaternion(),s=new T.Vector3();
  matrix.decompose(p,q,s);
  // Change from right-handed Y-up metres to left-handed Z-up centimetres.
  return [...ue(p),q.z,-q.x,-q.y,q.w,s.z,s.x,s.y];
}

export function captureMotion(root,bindings,open,close) {
  root.updateMatrixWorld(true);
  const motions=new Map();
  for (const [id,objects] of bindings) for (const object of objects) {
    const record=o=>motions.set(o,{id,closed:o.matrixWorld.clone()});
    record(object);
    object.traverse(o=>{ if (o.userData.slideRail || o.userData.mixerLiftArm) record(o); });
  }
  open();
  root.updateMatrixWorld(true);
  for (const [object,entry] of motions) entry.open=object.matrixWorld.clone();
  close();
  root.updateMatrixWorld(true);
  return motions;
}

function materialInfo(m,o,scene) {
  const tag=m.userData,part=o.userData.part||'';
  const surface=tag.surfaceKind||'', hex=m.color?.getHexString()||'ffffff';
  const glass=!!(tag.architecturalGlass || tag.alphaGlazing || o.userData.glazing ||
    (m.transparent && m.opacity<.4 && (part.includes('glas')||hex==='f6faf8')));
  const glow=tag.kitchenLed?'strip':m.emissive?.getHex()>0 && m.emissiveIntensity>0?'lamp':'';
  let family='plain', role='', roughness=m.roughness??.73, metallic=m.metalness||0;
  let colour=m.color?.toArray()||[1,1,1];
  if (glass) { colour=[.14,.21,.23]; roughness=.075; }
  else if (part==='worktop'||tag.architecturalRole==='worktop'||surface==='stone') {
    family='stone';role='stone';roughness=.32;
  } else if (tag.productId==='dry-floor'||tag.architecturalRole==='floor') {
    family='floor';colour=[1,1,1];roughness=.35;
  } else if (surface==='plaster'||tag.architecturalRole==='ceiling') family='plaster';
  else if (surface==='wood'||surface==='terrace') family='wood';
  else if (scene==='kitchen' && tag.architecturalInterior && surface==='paint') {
    role=o.userData.finishGroup || (o.userData.id?.startsWith('upper-')?'upper':'base');
    roughness=.37;
  } else if (part==='fridge-door') {roughness=.27;metallic=.84;}
  else if (part==='cooktop-glass'||part==='oven-door') {roughness=.105;metallic=.28;}
  if (scene==='kitchen' && hex==='a1a6a1') colour=[.022,.025,.026];
  if (tag.scanFamily && o.geometry.attributes.uv) { family=tag.scanFamily;role=''; }
  return {family,role,dressing:!!o.userData.dressing,colour:colour.map(x=>+x.toFixed(4)),roughness,metallic,glass,glow};
}

// Subdivide long flat faces only. No smoothing, silhouette or edge changes.
// Intermediate vertices carry the local indirect light without a runtime lightmap lookup.
function refine(part,limit) {
  const src=part.indices,points=part.points,next=[],cache=new Map();
  function half(a,b) {
    const key=Math.min(a,b)*1e7+Math.max(a,b);
    if (cache.has(key)) return cache.get(key);
    const point=points[a],other=points[b],mid=points.length;
    points.push({p:point.p.clone().lerp(other.p,.5),n:point.n.clone().lerp(other.n,.5).normalize(),
      uv:point.uv.clone().lerp(other.uv,.5)});
    cache.set(key,mid);
    return mid;
  }
  function split(a,b,c,depth=0) {
    const A=points[a].p,B=points[b].p,C=points[c].p;
    const ab=A.distanceToSquared(B),bc=B.distanceToSquared(C),ca=C.distanceToSquared(A);
    if (depth>=13 || Math.max(ab,bc,ca)<=limit*limit) {next.push(a,b,c);return;}
    if (bc>ab && bc>=ca) [a,b,c]=[b,c,a];
    else if (ca>ab && ca>bc) [a,b,c]=[c,a,b];
    const m=half(a,b);
    split(a,m,c,depth+1);split(m,b,c,depth+1);
  }
  for(let i=0;i<src.length;i+=3) split(src[i],src[i+1],src[i+2]);
  part.indices=next;
}

function uvFor(p,n,family) {
  // World-space metric mapping freezes into the object when a door opens.
  const ax=Math.abs(n.x),ay=Math.abs(n.y),az=Math.abs(n.z);
  const scale=family==='stone'?1.2:family==='wood'?1.5:1;
  if(ay>ax&&ay>az) return new T.Vector2(p.x/scale,p.z/scale);
  return new T.Vector2((ax>az?p.z:p.x)/scale,-p.y/scale);
}

export function collect(root,motions,scene) {
  root.updateMatrixWorld(true);
  const groups=new Map(),instance=new T.Matrix4();
  let seen=0;
  root.traverseVisible(o=>{
    const data=o.userData;
    // Keep the four surveyed power points, never their marker rings,
    // photo metadata, previous proposals or superseded contractor points.
    const fixture=scene==='kitchen' && ['sink-power','socket','double','tower-low'].includes(o.parent?.userData?.servicePoint?.station)
      && /^electrical-(faceplate|inset|socket-)/.test(data.part||'');
    if(!o.isMesh||data.furnitureCollisionProxy||data.sceneUi||data.shadowOnly||data.activeOpening||
      (data.electricalId&&!fixture) || /marker|annotation|highlight|collision|occlusion|label/.test(data.part||'')) return;
    let motion=null;
    for(let node=o;node;node=node.parent) {
      if(node.userData.shadowOnly||(!fixture&&node.userData.serviceLayer==='electrical')||node.userData.serviceLayer==='water') return;
      if(!motion) motion=motions.get(node);
    }
    const g=o.geometry, pos=g.attributes.position;
    if (!pos?.count) return;
    if (!g.attributes.normal) g.computeVertexNormals();
    if(g.index && g.attributes.uv && !g.attributes.tangent && data.furnitureRender) g.computeTangents();
    const normal=g.attributes.normal,index=g.index;
    const ranges=Array.isArray(o.material)?g.groups:[{start:0,count:index?.count||pos.count}];
    for (const range of ranges) {
      const m=Array.isArray(o.material)?o.material[range.materialIndex]:o.material;
      if(!m||!m.visible||!m.colorWrite||m.opacity<.01) continue;
      const surface=materialInfo(m,o,scene);
      // Preserve these static groups independently for dimensional checks
      // on the exported Unreal vertices, after all transforms and batching.
      if(scene!=='building'){
        if(data.navigationSurface&&(scene==='kitchen'||data.roomId==='kitchen'))surface.measure='tile';
        if(['worktop','home-sink-worktop'].includes(data.part))surface.measure='counter';
        if(['island-worktop','home-island-top'].includes(data.part))surface.measure='island';
      }
      if(m.transparent&&m.opacity<.5&&!surface.glass) continue;
      const storey=Number.isInteger(data.exportStorey)?data.exportStorey:-1;
      const shell=!!data.exportShell;
      const partName=String(data.part||'');
      const yard=/shed/.test(partName)?'shed':/pergola/.test(partName)?'pergola':/fence/.test(partName)?'fence':'';
      const from=pose(motion?.closed||identity),to=pose(motion?.open||identity);
      const key=JSON.stringify([motion?.id,from,to,surface,storey,shell,yard]);
      const batch=groups.get(key)||{from,to,surface,action:motion?.id||'',storey,shell,yard,points:[],indices:[]};
      groups.set(key,batch);
      for(let copy=0;copy<(o.isInstancedMesh?o.count:1);copy++) {
        const world=o.matrixWorld.clone();
        if(o.isInstancedMesh){o.getMatrixAt(copy,instance);world.multiply(instance);}
        if(Math.abs(world.determinant())<1e-14) continue;
        const mirrored=world.determinant()<0,transform=new T.Matrix3().getNormalMatrix(world);
        const remap=new Map();
        const point=id=>{
          if(remap.has(id))return remap.get(id);
          const p=new T.Vector3().fromBufferAttribute(pos,id).applyMatrix4(world);
          const n=new T.Vector3().fromBufferAttribute(normal,id).applyMatrix3(transform).normalize();
          if(n.lengthSq()<.01) n.set(0,1,0);
          const scan=surface.family.startsWith('scan');
          const uv=scan?new T.Vector2().fromBufferAttribute(g.attributes.uv,id):uvFor(p,n,surface.family);
          const t=scan&&g.attributes.tangent?new T.Vector3().fromBufferAttribute(g.attributes.tangent,id).transformDirection(world):null;
          const i=batch.points.push({p,n,uv,t,sign:t?g.attributes.tangent.getW(id):0})-1;
          remap.set(id,i);return i;
        };
        const id=i=>point(index?index.getX(i):i);
        for (let i=range.start;i<range.start+range.count;i+=3) {
          const a=id(i),b=id(i+1),c=id(i+2);
          if(a!==b&&b!==c&&a!==c) batch.indices.push(a,mirrored?c:b,mirrored?b:c);
        }
        seen++;
      }
    }
  });
  const parts=Array.from(groups.values()).filter(p=>p.indices.length);
  console.log(scene,seen,'mesh ranges into',parts.length,'batches');
  return parts;
}

export async function writeMesh(name,parts,info,output,art) {
  const lighting=name==='kitchen'?bakeScene(parts):null;
  if(lighting) await lighting.probe(join(art,'RoomProbe.hdr'));
  const chunks=[],sections=[];
  let offset=0;
  for (const part of parts) {
    const {from,to,surface,action}=part;
    if (lighting&&!surface.glass&&!surface.glow&&!surface.family.startsWith('scan')) refine(part,action ? .22 : .16);
    const {points,indices}=part;
    const buffer=Buffer.alloc(points.length*stride+indices.length*4);
    const quat=new T.Quaternion(...from.slice(3,7)).invert(),origin=new T.Vector3(...from).multiplyScalar(.01);
    const scale=new T.Vector3(...from.slice(7));
    const dir=new T.Vector3(),tangent=new T.Vector3(),bitangent=new T.Vector3();
    for (let i=0;i<points.length;i++) {
      const {p,n,uv}=points[i];
      const pos=new T.Vector3(...direction(p)).sub(origin).applyQuaternion(quat).divide(scale).multiplyScalar(100);
      dir.set(...direction(n)).applyQuaternion(quat).multiply(scale).normalize();
      const ax=Math.abs(n.x),ay=Math.abs(n.y),az=Math.abs(n.z);
      const horizontal=ay>ax&&ay>az;
      tangent.set(...(ax>az&&!horizontal?[-1,0,0]:[0,1,0])).applyQuaternion(quat);
      tangent.addScaledVector(dir,-dir.dot(tangent)).normalize();
      bitangent.set(...(horizontal?[-1,0,0]:[0,0,-1])).applyQuaternion(quat);
      let flip=dir.clone().cross(tangent).dot(bitangent)<0;
      if(points[i].t?.lengthSq()>.1){
        tangent.set(...direction(points[i].t)).applyQuaternion(quat).normalize();
        flip=points[i].sign>0;
      }
      const values=[...pos.toArray(),...dir.toArray(),uv.x,uv.y,...tangent.toArray()];
      if (!values.every(Number.isFinite)) throw Error('Non-finite '+name+' vertex');
      values.forEach((v,j)=>buffer.writeFloatLE(v,i*stride+4*j));
      const light=lighting && !surface.glass&&!surface.glow?lighting.shade(p,n):[255,0,0];
      buffer.set([...light,Number(flip)],i*stride+44);
    }
    indices.forEach((v,i)=>buffer.writeUInt32LE(v,points.length*stride+i*4));
    sections.push({
      offset,vertices:points.length,indices:indices.length,from,to,action,...surface,
      ...(Number.isInteger(part.storey)?{storey:part.storey}:{}),
      ...(part.shell?{shell:true}:{}),
      ...(part.yard?{yard:part.yard}:{})
    });
    chunks.push(buffer);offset+=buffer.length;
  }
  const manifest={format:1,stride,sections,...info};
  await writeFile(join(output,name+'.mesh'),Buffer.concat(chunks));
  await writeFile(join(output,name+'.json'),JSON.stringify(manifest));
  console.log(name,offset,'bytes',sections.reduce((n,s)=>n+s.indices/3,0),'triangles');
}
