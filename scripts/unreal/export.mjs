import {readFile,writeFile,mkdir,copyFile,rm} from 'node:fs/promises';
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
import {normalizeHomeSettings,ROOMS,DOORS,WINDOWS,ALL_HOME_PARTS,FURNITURE,
  PLOT,HOUSE,PUBLIC_ENTRY,ENTRANCE_SERVICES,polygonBounds,collisionBoxes,clearStandingPosition} from '../../src/home-model.mjs';
import {TALL_RUN} from '../../src/kitchen-return.mjs';
import {SOFFIT,OVEN,DRAWER_PITCH,SURVEY} from '../../src/kitchen-production.mjs';
import {LONG,SHORT,UPPERS,ISLAND_UNITS,COUNTER,WINDOW,DEFAULTS,ROOM,ISLAND,MATERIALS,STONES,getModule} from '../../src/model.mjs';
import {OPENINGS,OPENING_IDS} from '../../src/openings.mjs';
import {captureMotion,collect,writeMesh,ue} from './geometry.mjs';
import {tourManifest,tourViews,furnitureCatalog,districtMembers} from './tour.mjs';
import {studioManifest,floorMaps,collectDoorBindings} from './studio.mjs';
import {writeFurnitureLibrary} from './furniture.mjs';

const root=fileURLToPath(new URL('../../',import.meta.url));
const out=join(root,'unreal/Content/StudioData'),art=join(root,'unreal/SourceArt');
for (const dir of [out,art,join(out,'furniture-layouts')]) await mkdir(dir,{recursive:true});
await rm(join(out,'version.txt'),{force:true});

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
    room:ROOM,tallRun:TALL_RUN,island:ISLAND,
    production:{long:LONG,short:SHORT,uppers:UPPERS,island:ISLAND_UNITS,window:WINDOW,counter:COUNTER,
      soffit:SOFFIT,oven:OVEN,drawers:DRAWER_PITCH,stations:SURVEY},
    lamps:lamps(model.group),
    paints:swatches(MATERIALS),stones:swatches(STONES),
    actions:OPENINGS.map(o=>({id:o.id,label:getModule(o.cabinetId).he+' · '+o.he,needs:o.requires})),
    views:[
      camera('האי',[5.77,1.56,5.68],[2.69,1.29,1.01]),
      camera('מול השיש',[2.67,1.62,4.34],[2.69,1.26,.46]),
      camera('אזור הבישול',[4.12,1.48,1.64],[3.58,1.19,.19]),
      camera('כיור',[2.74,1.48,1.65],[2.09,1.04,.29]),
      // Fit floor to trim on wide, landscape phones with the 74° camera.
      camera('מקרר ומזווה',[5.65,1.44,4.9],[.6,1.44,1.75]),
      camera('מבט על',[2.78,6.23,1.84],[2.78,.45,1.64])
    ]
  };
  await writeMesh('kitchen',collect(model.group,motions,'kitchen'),info,out,art);model.dispose();
}
const settings=normalizeHomeSettings({cutaway:false,openDoors:[],showWater:false,showElectrical:false,showContractorMep:false,showSecurityCameras:false});
function describe(id) {
  const [kind,key]=id.split(':');
  if(kind==='door') return DOORS.find(o=>o.id===key)?.he||'דלת';
  if(kind==='shutter') return 'תריס · '+[...DOORS,...WINDOWS].find(o=>o.id===key).he;
  const item=ALL_HOME_PARTS.find(o=>o.id===id);
  const piece=FURNITURE.find(f=>f.id===kind);
  const room=ROOMS.find(r=>r.id===piece?.roomId)?.he;
  const service={'entry-pipes':'צנרת','entry-hot-water':'מים חמים','entry-unseen':'ארון שירות'};
  return [service[kind]||room,item?.he||kind].filter(Boolean).join(' · ');
}

// Preserve the plan's axis-aligned wall gaps, doors, furniture and fenced plot.
// Source (x,z) metres become Unreal (-z,x) centimetres.
function walkPlan(boxes) {
  const bounds=b=>[-b.maxZ*100,b.minX*100,-b.minZ*100,b.maxX*100];
  const yardOf=b=>b.shedWall||b.shedDoor||b.shedShelf||b.shedApplianceId?'shed':b.pergolaPostId?'pergola':'';
  const fixed=boxes.map(b=>({bounds:bounds(b),action:b.doorId?'door:'+b.doorId:b.shedDoor?'garden-shed:door':'',yard:yardOf(b)}));
  const open=collisionBoxes(DOORS.map(d=>d.id),true,['patio']);
  for(const b of open){
    if(b.doorId)fixed.push({bounds:bounds(b),action:''}); // fixed half of the slider
    if(b.shutterId)fixed.push({bounds:bounds(b),action:'shutter:'+b.shutterId});
  }
  const r=HOUSE.playerRadius,entry=ENTRANCE_SERVICES.context,plot=polygonBounds(PLOT);
  return {radius:r*100,blocks:fixed,
    plot:bounds({minX:plot.minX+r,maxX:plot.maxX-r,minZ:plot.minZ+r,maxZ:plot.maxZ-r}),
    entry:bounds({minX:entry.minX-r,maxX:entry.maxX-r,minZ:entry.minZ+r,maxZ:entry.maxZ-r}),
    outside:bounds(polygonBounds(PUBLIC_ENTRY))};
}

async function apartment() {
  const model=createHomeScene(settings,{mode:'overview',context:false,daylight:false});
  const bindings=model.motions.map(m=>[m.id,[m.object]]);
  const move=open=>{for(const m of model.motions) m.object[m.axis][m.property]=open?m.openTarget:m.closedTarget??0;};
  move(false);
  const motions=captureMotion(model.group,bindings,()=>move(true),()=>move(false));
  const boxes=collisionBoxes();
  const views=[camera('דירת גן',[9,18,17],[6,0,6])];
  for (const r of ROOMS) {
    if(!r.walk||!r.polygon.length)continue;
    const [x,z]=clearStandingPosition(r.walk,boxes),mid=new T.Vector2();
    for(const point of r.polygon)mid.add(new T.Vector2(...point));
    mid.multiplyScalar(1/r.polygon.length).sub(new T.Vector2(x,z));
    if(mid.length()<.2)mid.set(0,-1);
    mid.normalize();
    views.push(camera(r.he,[x,1.61,z],[x+mid.x*2,1.32,z+mid.y*2]));
  }
  const parts=collect(model.group,motions,'home');
  const actions=[...new Set(parts.map(p=>p.action).filter(Boolean))].map(id=>({id,label:describe(id),needs:[]}));
  await writeMesh('home',parts,{actions,views,walk:walkPlan(boxes),lamps:lamps(model.group)},out,art);
  model.dispose();
}
async function building() {
  const group=new T.Group(),resources=[];
  // Walk mode includes traced interiors for 4102. Furniture stays out of the
  // bake so the APK stays smaller; the native editor places runtime pieces.
  buildBuildingContext({group,resources,settings,mode:'walk',interactiveDoors:true});
  group.traverse(o=>{
    const part=o.userData.part||'';
    // Drop labels, furniture, and service overlays — native overlays come later.
    if (/building-unit-label|building-apartment-highlight|electrical-|water-|hvac-|safe-vent|annotation|highlight|marker/
      .test(part)||o.userData.furnitureRender||o.userData.serviceLayer) o.visible=false;
    if (!o.isMesh) return;
    const level=o.userData.level??o.userData.buildingFloor??o.userData.tourDoor?.level;
    o.userData.exportStorey=Number.isInteger(level)?level:-1;
    // Only true facade/balcony/roof shells are instanced across the district.
    o.userData.exportShell=/^building-(facade|balcony|roof|parapet)/.test(part)||/^lobby-entry/.test(part);
  });
  const tour=tourManifest();
  const maps=floorMaps(group);
  for (const floor of tour.floors) floor.map=maps[floor.level]||{level:floor.level,walls:[],doors:[],furniture:[]};
  const doors=collectDoorBindings(group);
  const bindings=doors.map(d=>[d.id,[d.object]]);
  const pose=opened=>{
    for (const d of doors) {
      d.object[d.door.axis][d.door.property]=opened?d.door.open:d.door.closed;
    }
  };
  pose(false);
  const motions=captureMotion(group,bindings,()=>pose(true),()=>pose(false));
  // Building doors start open, matching the public tour. Collision skips a
  // door block while its action amount stays above the walk threshold.
  pose(true);
  const parts=collect(group,motions,'building');
  const actions=doors.map(d=>({
    id:d.id,
    label:'דלת · '+d.door.id,
    needs:[],
    defaultOpen:d.door.defaultOpen!==false
  }));
  await writeMesh('building',parts,{
    actions,
    views:tourViews(tour),
    lamps:[],
    tour,
    district:districtMembers()
  },out,art);
  for(const r of resources)r.dispose?.();
  await writeFile(join(out,'furniture-catalog.json'),JSON.stringify(furnitureCatalog()));
  await writeFile(join(out,'studio.json'),JSON.stringify(studioManifest()));
  await writeFurnitureLibrary(out);
}
await kitchen();
await apartment();
await building();
unbind();
await writeFile(join(out,'version.txt'),'Kitchen Sim UE5.9 • geometry 1 • revision 9\n');
