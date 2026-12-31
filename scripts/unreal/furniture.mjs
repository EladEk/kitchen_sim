/**
 * Furniture layouts and GLB mesh library for the Unreal Android app.
 * Layouts reuse home-model placements (Elad's apartment 4 / garden home).
 * Meshes reuse the same furniture-r116 GLB templates as the web editor.
 */
import * as T from 'three';
import {writeFile} from 'node:fs/promises';
import {join} from 'node:path';
import {COMPLETE_FURNITURE_KINDS,instantiateCompleteFurniture} from '../../src/complete-furniture.mjs';
import {FURNITURE} from '../../src/home-model.mjs';
import {EDITOR_MODELS} from '../../public-view/apartment-editor-scene.mjs';
import {stride} from './geometry.mjs';

const KIND_MAP={
  sofa:'sofa',coffee:'coffee',console:'console_table',bed:'bed',desk:'desk',
  wardrobe:'wardrobe','office-cabinet':'wardrobe','office-chair':'office_chair',
  tv:'tv_wall',dining:'dining',washer:'washer',tub:null,vanity:null,
  'wall-toilet':null,'wall-basin':null,shower:null,'outdoor-kitchen':null
};

/** Extra catalog→GLB aliases beyond EDITOR_MODELS for apartment-4 defaults. */
const EXTRA_MODELS={
  wardrobe:'bookcase',sliding_wardrobe:'bookcase',wardrobe_open:'bookcase',
  wardrobe_drawers:'bookcase',service_cabinet:'bookcase',shoe_cabinet:'bookcase',
  console_table:'desk',sideboard:'media',tv_console:'media',tv_wall:'tv',
  dresser:'bookcase',nightstand:'nightstand',washer:'media',fridge:'media',
  kitchen_tall:'bookcase',kitchen_wall:'bookcase',kitchen_base:'media'
};

function catalogKind(item){
  if(item.kind==='bed')return item.w>1.4?'double_bed':'bed';
  return KIND_MAP[item.kind]??null;
}

/** Home furniture → Unreal centimetre layout (same axes as SourceToUnreal). */
export function defaultFurnitureLayouts(){
  const items=[];
  for(const f of FURNITURE){
    const kind=catalogKind(f);if(!kind)continue;
    const [x,z]=f.position;
    items.push({
      id:f.id,kind,
      // Unreal plan XY cm, feet Z. Yaw matches web rotation about up.
      position:[-z*100,x*100,(f.y||0)*100],
      yaw:-(f.rotation||0)*180/Math.PI,
      w:f.w*100,d:f.d*100,h:f.h*100
    });
  }
  const layout={format:'KitchenSimFurnitureLayout',version:1,items};
  return {
    '4102:0:4':{...layout,scope:'4102:0:4'},
    home:{...layout,scope:'home'}
  };
}

export function furnitureModelMap(){
  return {...EDITOR_MODELS,...EXTRA_MODELS};
}

/**
 * Pack each COMPLETE_FURNITURE GLB template as a unit-metre mesh in Unreal
 * centimetres (X=width, Y=depth, Z=height). Runtime scales by item W/D/H / 100.
 */
export async function writeFurnitureLibrary(output){
  const kinds={},chunks=[],sections=[];
  let offset=0;
  for(const model of COMPLETE_FURNITURE_KINDS){
    const root=instantiateCompleteFurniture(model,{w:1,h:1,d:1});
    root.updateMatrixWorld(true);
    const parts=[];
    root.traverse(o=>{
      if(!o.isMesh||o.userData.furnitureCollisionProxy)return;
      const geometry=o.geometry;if(!geometry?.attributes?.position)return;
      const index=geometry.index?geometry.index.array:null;
      const pos=geometry.attributes.position;
      const nor=geometry.attributes.normal;
      const uv=geometry.attributes.uv;
      const world=o.matrixWorld;
      const vertices=[],indices=[];
      for(let i=0;i<pos.count;i++){
        const p=new T.Vector3().fromBufferAttribute(pos,i).applyMatrix4(world);
        const n=nor?new T.Vector3().fromBufferAttribute(nor,i).transformDirection(world).normalize()
          :new T.Vector3(0,1,0);
        const u=uv?uv.getX(i):0,v=uv?uv.getY(i):0;
        // three.js metres (X width, Y up, Z depth) → Unreal cm (X width, Y depth, Z up)
        vertices.push({
          p:[p.x*100,p.z*100,p.y*100],
          n:[n.x,n.z,n.y],
          uv:[u,v],
          t:[1,0,0],sign:0
        });
      }
      if(index){for(let i=0;i<index.length;i++)indices.push(index[i]);}
      else{for(let i=0;i<pos.count;i++)indices.push(i);}
      const family=o.material?.userData?.scanFamily||'wood';
      const colour=o.material?.color?o.material.color.toArray():[0.72,0.62,0.48];
      parts.push({family,colour,roughness:o.material?.roughness??0.55,metallic:o.material?.metalness??0,
        vertices,indices});
    });
    root.traverse(o=>{if(o.isMesh){/* owned by instantiate */}});
    const kindSections=[];
    for(const part of parts){
      if(part.indices.length<3||part.vertices.length<3)continue;
      const buffer=Buffer.alloc(part.vertices.length*stride+part.indices.length*4);
      for(let i=0;i<part.vertices.length;i++){
        const {p,n,uv,t,sign}=part.vertices[i];
        const values=[...p,...n,...uv,...t];
        values.forEach((v,j)=>buffer.writeFloatLE(v,i*stride+4*j));
        buffer.set([255,0,0,sign],i*stride+44);
      }
      part.indices.forEach((v,i)=>buffer.writeUInt32LE(v,part.vertices.length*stride+i*4));
      const section={offset,vertices:part.vertices.length,indices:part.indices.length,
        family:part.family,colour:part.colour,roughness:part.roughness,metallic:part.metallic};
      kindSections.push(section);
      sections.push(section);
      chunks.push(buffer);
      offset+=buffer.length;
    }
    if(kindSections.length)kinds[model]=kindSections;
  }
  const manifest={format:'KitchenSimFurnitureLibrary',version:1,stride,models:kinds,map:furnitureModelMap()};
  await writeFile(join(output,'furniture-library.mesh'),Buffer.concat(chunks));
  await writeFile(join(output,'furniture-library.json'),JSON.stringify(manifest));
  const layouts=defaultFurnitureLayouts();
  for(const [scope,layout] of Object.entries(layouts)){
    await writeFile(join(output,'furniture-layouts',`${scope.replaceAll(':','__')}.json`),JSON.stringify(layout));
  }
  // Also write under the exact scope filenames used by LoadFurnitureLayout fallbacks.
  await writeFile(join(output,'furniture-layouts','4102__0__4.json'),JSON.stringify(layouts['4102:0:4']));
  await writeFile(join(output,'furniture-layouts','home.json'),JSON.stringify(layouts.home));
  console.log('furniture library',Object.keys(kinds).length,'models',offset,'bytes',
    'default items',layouts['4102:0:4'].items.length);
  return manifest;
}
