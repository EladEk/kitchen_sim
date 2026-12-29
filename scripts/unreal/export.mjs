import {readFile,writeFile,mkdir,copyFile} from 'node:fs/promises';
import {fileURLToPath} from 'node:url';
import {join} from 'node:path';
import sharp from 'sharp';
import {createHash} from 'node:crypto';
import {dressIsland} from './dressing.mjs';
import * as T from 'three';
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js';
import {MeshoptDecoder} from 'three/addons/libs/meshopt_decoder.module.js';
import {bindCompleteFurniture,furnitureTemplatesFromGLTF} from '../../src/complete-furniture.mjs';
import {createKitchen} from '../../src/scene.js';
import {createHomeScene} from '../../src/home-scene.js';
import {buildBuildingContext} from '../../src/building-scene.js';
import {BUILDING_CENTER} from '../../src/building-layout.mjs';
import {normalizeHomeSettings,ROOMS} from '../../src/home-model.mjs';
import {DEFAULTS,ROOM,ISLAND,MATERIALS,STONES,getModule} from '../../src/model.mjs';
import {OPENINGS,OPENING_IDS} from '../../src/openings.mjs';
import {captureMotion,collect,writeMesh,ue} from './geometry.mjs';

const root=fileURLToPath(new URL('../../',import.meta.url));
const out=join(root,'unreal/Content/StudioData'),art=join(root,'unreal/SourceArt');
for (const dir of [out,art]) await mkdir(dir,{recursive:true});

// Preserve the exact embedded texture assigned by GLTFLoader. Translate WebP
// once to lossless PNG for Unreal's asset importer, including normal and ORM.
globalThis.self=globalThis;
const embedded=new Map();
globalThis.createImageBitmap=async blob=>{
  const image=Buffer.from(await blob.arrayBuffer());
  const tag='Tex'+createHash('sha256').update(image).digest('hex').slice(0,16);
  embedded.set(tag,image);
  return {tag,close(){}};
};
const assets=join(root,'public-view/assets');
const bytes=await readFile(join(assets,'furniture-r116/furniture.glb'));
const gltf=await new GLTFLoader().setMeshoptDecoder(MeshoptDecoder)
  .parseAsync(bytes.buffer.slice(bytes.byteOffset,bytes.byteOffset+bytes.length),'');
const families={},written=new Map();
gltf.scene.traverse(o=>{
  for (const material of [o.material].flat().filter(Boolean)) {
    const maps={};
    for (const [type,map] of [['Colour',material.map],['Normal',material.normalMap],['ORM',material.roughnessMap]]) {
      const tag=map?.image?.tag;
      if(!tag)continue;
      const file=tag+type;
      maps[type]=file;
      if(!written.has(file))written.set(file,sharp(embedded.get(tag)).png().toFile(join(art,file+'.png')));
    }
    if(!maps.Colour)continue;
    const family='scan'+createHash('sha256').update(JSON.stringify(maps)).digest('hex').slice(0,12);
    material.userData.scanFamily=family;
    families[family]=maps;
  }
});
await Promise.all(written.values());
await writeFile(join(art,'scans.json'),JSON.stringify(families));
const unbind=bindCompleteFurniture(furnitureTemplatesFromGLTF(gltf).templates);

const textures={
  StoneColour:'pbr-r183/worktop_diff.jpg',StoneNormal:'pbr-r183/worktop_nor_gl.jpg',
  StoneRough:'pbr-r183/worktop_rough.jpg',PlasterNormal:'pbr-r183/plaster_nor_gl.jpg',
  PlasterRough:'pbr-r183/plaster_rough.jpg',WoodColour:'pbr-r189/parquet_diff.jpg',
  WoodNormal:'pbr-r189/parquet_nor_gl.jpg',WoodRough:'pbr-r189/parquet_rough.jpg',
  FloorNormal:'pbr-r189/porcelain_nor_gl.jpg',FloorRough:'pbr-r189/porcelain_rough.jpg'
};
for(const [key,path] of Object.entries(textures)) await copyFile(join(assets,path),join(art,key+'.jpg'));
await copyFile(join(root,'public/materials/runtime/MI402439-sample.png'),join(art,'FloorColour.png'));
const swatches=choices=>choices.map(m=>({name:m.he,colour:new T.Color(m.color).toArray(),wood:!!m.wood}));
const camera=(name,eye,look)=>({name,eye:ue(new T.Vector3(...eye)),look:ue(new T.Vector3(...look))});
const lamps=group=>{
  const values=[];
  group.traverseVisible(o=>{
    if(o.isSpotLight&&o.userData.fixtureLight) values.push(ue(o.getWorldPosition(new T.Vector3())));
  });
  return values;
};
async function kitchen() {
  const model=createKitchen({...DEFAULTS,buildingShadows:false,showElectrical:false,showWater:false});
  dressIsland(model.group);
  const motions=captureMotion(model.group,model.openingObjects,
    ()=>model.updateKinematics({openParts:OPENING_IDS}),()=>model.updateKinematics({openParts:[]}));
  const info={
    room:ROOM,island:ISLAND,lamps:lamps(model.group),
    paints:swatches(MATERIALS),stones:swatches(STONES),
    actions:OPENINGS.map(o=>({id:o.id,label:getModule(o.cabinetId).he+' · '+o.he,needs:o.requires})),
    views:[
      camera('האי',[5.55,1.54,5.16],[2.61,1.2,1.07]),
      camera('מול השיש',[2.67,1.62,4.34],[2.69,1.26,.46]),
      camera('אזור הבישול',[4.64,1.48,1.91],[3.55,1.16,.19]),
      camera('כיור',[2.77,1.48,1.65],[1.76,1.04,.29]),
      camera('מקרר ומזווה',[3.15,1.52,2.73],[.36,1.24,1.91]),
      camera('מבט על',[2.78,6.23,1.84],[2.78,.45,1.64])
    ]
  };
  await writeMesh('kitchen',collect(model.group,motions,'kitchen'),info,out,art);model.dispose();
}
const settings=normalizeHomeSettings({cutaway:false,openDoors:[],showWater:false,showElectrical:false,showContractorMep:false,showSecurityCameras:false});
async function apartment() {
  const model=createHomeScene(settings,{mode:'overview',context:false,daylight:false});
  const bindings=model.motions.map(m=>[m.id,[m.object]]);
  const move=open=>{for(const m of model.motions) m.object[m.axis][m.property]=open?m.openTarget:m.closedTarget??0;};
  move(false);
  const motions=captureMotion(model.group,bindings,()=>move(true),()=>move(false));
  const views=[camera('דירת גן',[9,18,17],[6,0,6])];
  for (const r of ROOMS) {
    if(!r.walk||!r.polygon.length)continue;
    const [x,z]=r.walk,mid=new T.Vector2();
    for(const point of r.polygon)mid.add(new T.Vector2(...point));
    mid.multiplyScalar(1/r.polygon.length).sub(new T.Vector2(x,z));
    if(mid.length()<.2)mid.set(0,-1);
    mid.normalize();
    views.push(camera(r.he,[x,1.61,z],[x+mid.x*2,1.32,z+mid.y*2]));
  }
  const parts=collect(model.group,motions,'home');
  const actions=[...new Set(parts.map(p=>p.action).filter(Boolean))].map(id=>({id,label:id.startsWith('door:')?'דלת':id.startsWith('shutter:')?'תריס':'ריהוט',needs:[]}));
  await writeMesh('home',parts,{actions,views,lamps:lamps(model.group)},out,art);
  model.dispose();
}
async function building() {
  const group=new T.Group(),resources=[];
  buildBuildingContext({group,resources,settings,mode:'building'});
  // The exterior tour uses the envelope and visible service/core architecture.
  group.traverse(o=>{
    if (/interior-wall|building-unit-label/.test(o.userData.part||'')||o.userData.furnitureRender) o.visible=false;
  });
  const [x,y,z]=BUILDING_CENTER;
  const views=[[37,15,42],[-38,12,38],[-38,16,-37],[37,13,-40],[0,55,4]]
    .map(([dx,dy,dz],i)=>camera(['חזית','פינה','עורף','צד','גג'][i],[x+dx,y+dy,z+dz],[x,y,z]));
  await writeMesh('building',collect(group,new Map(),'building'),{actions:[],views,lamps:[]},out,art);
  for(const r of resources)r.dispose?.();
}
await kitchen();
await apartment();
await building();
unbind();
await writeFile(join(out,'version.txt'),'Kitchen Sim UE5.9 • geometry 1\n');
