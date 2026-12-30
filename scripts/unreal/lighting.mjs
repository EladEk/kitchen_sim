// Offline diffuse visibility and a local high dynamic range reflection probe.
// All geometry here is in metres, in the coordinate system of the source model.
import {BufferGeometry, Float32BufferAttribute, Ray, Vector3, DoubleSide} from 'three';
import {UPPERS,WINDOW} from '../../src/model.mjs';
import {MeshBVH} from 'three-mesh-bvh';
import {writeFile} from 'node:fs/promises';

const clamp = x => Math.max(0, Math.min(1,x));
const up = new Vector3(0,1,0), right = new Vector3(1,0,0);
export function bakeScene(parts) {
  const windowSamples=[.25,.75].map(t=>(WINDOW.x+t*WINDOW.width)/1000);
  const stripStarts=UPPERS.map(m=>m.x/1000),stripEnd=stripStarts[3]+UPPERS[3].w/1000;
  const vertices=[], indices=[], colours=[];
  for (const part of parts) {
    if (part.surface.glass || part.surface.glow || part.surface.dressing) continue;
    const offset=vertices.length/3;
    for (const {p} of part.points) vertices.push(p.x,p.y,p.z);
    for (const i of part.indices) indices.push(offset+i);
    for (let i=0; i<part.indices.length; i+=3) colours.push(part.surface.colour);
  }
  const g=new BufferGeometry();
  g.setAttribute('position',new Float32BufferAttribute(vertices,3));
  g.setIndex(indices);
  const bvh=new MeshBVH(g,{indirect:true});
  const ray=new Ray(),axis=new Vector3(),side=new Vector3(),toWindow=new Vector3(),cache=new Map();
  // More hemisphere samples and a finer cache reduce blotches on large white doors.
  const samples=Array.from({length:28},(_,i)=>{
    const t=(i+.5)/28,phi=i*2.39996323;
    return [Math.cos(phi)*Math.sqrt(t), Math.sin(phi)*Math.sqrt(t), Math.sqrt(1-t)];
  });
  function shade(p,n) {
    const key=[p.x*96,p.y*96,p.z*96,n.x*8,n.y*8,n.z*8].map(Math.round).join(',');
    if (cache.has(key)) return cache.get(key);
    axis.crossVectors(Math.abs(n.y)<.98?up:right,n).normalize();
    side.crossVectors(n,axis);
    ray.origin.copy(p).addScaledVector(n,.002);
    let ao=0;
    // Short range (~35 cm): only local contact darkening, not mid-room smudges.
    const reach=.35;
    for (const [x,y,z] of samples) {
      ray.direction.copy(n).multiplyScalar(z).addScaledVector(axis,x).addScaledVector(side,y);
      const hit=bvh.raycastFirst(ray,DoubleSide,.001,reach);
      if (hit) ao+=Math.pow(1-hit.distance/reach,1.1);
    }
    // Window and strip response remain separate and are mixed by the UE day/night presets.
    let sky=0;
    for (const x of windowSamples) {
      toWindow.set(x,1.74,.055).sub(ray.origin);
      const d=toWindow.length();
      ray.direction.copy(toWindow).normalize();
      const cosine=n.dot(ray.direction);
      if (cosine>0 && !bvh.raycastFirst(ray,DoubleSide,.002,d-.02)) sky+=cosine/(1+d*d*.48);
    }
    const strip = p.x>stripStarts[0] && p.x<stripEnd && (p.x<stripStarts[2] || p.x>stripStarts[3])
      ? Math.exp(-3.5*Math.abs(p.z-.285)-2.4*Math.abs(1.42-p.y))*clamp(1.5-p.y+.35) : 0;
    // Soften AO so white cabinet fronts stay clean while corners still read.
    const occluded=ao/samples.length;
    const ambient=Math.max(.9, 1 - .32*occluded);
    const channels=[ambient,sky*.5,strip].map(c=>Math.round(clamp(c)*255));
    cache.set(key,channels);
    return channels;
  }
  async function probe(path) {
    const w=512,h=256,channels=Buffer.alloc(w*4),rows=[];
    const hdr=Buffer.from('#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y '+h+' +X '+w+'\n');
    ray.origin.set(2.31,1.43,1.14);
    for (let j=0;j<h;j++) {
      const el=Math.PI*(.5-(j+.5)/h);
      for (let i=0;i<w;i++) {
        const az=((i+.5)/w-.5)*Math.PI*2;
        ray.direction.set(Math.sin(az)*Math.cos(el),Math.sin(el),-Math.cos(az)*Math.cos(el));
        const hit=bvh.raycastFirst(ray,DoubleSide,0,9);
        let rgb;
        if (hit) {
          const p=hit.point;
          const lit=.34+.95/(1+p.distanceToSquared(new Vector3(.6,1.8,.15)))+.2*Math.max(0,hit.face.normal.y);
          rgb=colours[hit.faceIndex].map(c=>c*lit+.025);
        } else if (ray.direction.z<-.1 && ray.direction.x<0 && el<.54) rgb=[6.2,7.4,9];
        else rgb=el>.5?[.81,.78,.71]:el<-.16?[.29,.25,.21]:[.64,.61,.55];
        const e=Math.floor(Math.log2(Math.max(...rgb)))+1;
        for (let c=0;c<3;c++) channels[c*w+i]=Math.floor(rgb[c]*2**(8-e));
        channels[3*w+i]=e+128;
      }
      rows.push(Buffer.from([2,2,w>>8,w&255]));
      for(let k=0;k<w*4;k+=128) rows.push(Buffer.from([128]),Buffer.from(channels.subarray(k,k+128)));
    }
    await writeFile(path,Buffer.concat([hdr,...rows]));
  }
  return {shade,probe};
}
