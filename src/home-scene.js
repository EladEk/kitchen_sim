import {DRY_PORCELAIN} from './floor-appearance.mjs';
import {createSceneStateUpdater} from './scene-state.mjs';
import {applyArchitecturalMaterials} from './architectural-materials.mjs';
import {ROOM_WINDOW_IDS,ROOM_WINDOW_COLOR} from './room-survey-155.mjs';
import {splitWallReturnGeometry} from './wall-return-geometry.mjs';
import {addRoomCornerOcclusion} from './room-corner-occlusion.mjs';
import {FACADE_COLOR,FACADE_ROUGHNESS} from './facade-finish.mjs';
import {doorFrameGeometry} from './door-frame.mjs';
import {instantiateCompleteFurniture} from './complete-furniture.mjs';
import {RectAreaLightUniformsLib} from 'three/addons/lights/RectAreaLightUniformsLib.js';
import {createArchitecturalGlass} from './architectural-glass.mjs';
import {installWallCavity,installStoneCourses} from './building-finish-shaders.mjs';
import {createContactShadows} from './contact-shadows.mjs';
import {CEILING_COLOR,CEILING_MATERIAL} from './ceiling-finish.mjs';
import {buildOwnerCars} from './owner-parking-scene.mjs';
import {buildSecurityCameras} from './security-cameras.mjs';
import {commonSpace} from './common-spaces.mjs';
import {RESIDENTS_CLUB} from './residents-club.mjs';
import {buildEntranceServices} from './entrance-services-scene.js';
import {buildLightingPoints} from './home-lighting-scene.js';
import {buildDaylight} from './daylight-scene.js';
import {buildBuildingContext} from './building-scene.js';
import {BUILDING_CENTER,BUILDING_BOUNDS} from './building-layout.mjs';
import {parseDestination} from './building-navigation.mjs';
import * as THREE from 'three';
import {installLawnShading} from '../public-view/lawn-shading.mjs';
import {facadeSkinRows,appendFacadeVeneers} from './facade-veneers.mjs';
import {RoundedBoxGeometry} from 'three/addons/geometries/RoundedBoxGeometry.js';
import {HOUSE,HOUSE_OUTLINE,PLOT,TERRACE,SERVICE_APRON,PUBLIC_ENTRY,ROOMS,WALLS,CONSTRUCTION_WALLS,DOORS,WINDOWS,SHUTTERS,FURNITURE,furnitureForSettings,GARDEN_PLANTS,HOME_FINISHES,FLOOR_FINISHES,KITCHEN_ANCHOR,GARDEN_LAYOUT,WATER_LAYOUT,LIGHTING_LAYOUT,point,polygonBounds,insidePolygon,roomAt,openingPoint} from './home-model.mjs';
import {buildOutdoorKitchen} from './outdoor-kitchen.js';
import {claddingHeight,DOUBLE_GLAZED_IDS} from './home-building-spec.mjs';
import {SHUTTER_COVERS} from './home-photo-reference.mjs';
import {buildObservedArchitecture} from './home-observed-scene.js';
import {buildGardenArchitecture} from './home-garden-scene.js';
import {buildServiceYard} from './service-yard-scene.js';
import {buildExteriorDetails} from './home-exterior-scene.js';
import {createSurfacePalette,metricSurfaceUVs} from './surface-materials.mjs';
import {createSoftGeometry} from './soft-furnishings.mjs';
import {wallExteriorFaces,wallFaceMaterials} from './wall-face-finishes.mjs';
import {groundBuildingContains} from './ground-apartments.mjs';
import {INTERIOR_WHITE} from './interior-finish.mjs';
import {createVegasSink,vegasCutoutPath} from './sink.js';
import {KITCHEN_SINK as SINK} from './kitchen-sink.mjs';
import {createCeramicBowl,createSkyToilet} from './sanitary-fixtures.js';
import {createVeredKitchenTap} from './kitchen-tap.js';
import {roomHasOrderedCladding} from './home-finish-schedule.mjs';
import {buildElectricalPoints,buildWaterPoints} from './home-electrical-scene.js';
import {TALL_RUN as R} from './kitchen-return.mjs';
import {DRAWER_PITCH,OVEN,stoolX,stoolZ,SOFFIT} from './kitchen-production.mjs';
import {LONG,SHORT,UPPERS,ISLAND,ISLAND_UNITS,COUNTER,ROOM as KR,MATERIALS,STONES,DEFAULTS} from './model.mjs';

export function createHomeScene(settings,{mode='overview',selectedRoom='living',kitchenSettings=DEFAULTS,context=true,daylight=true}={}){
 const group=new THREE.Group(),picks=[],resources=[],motions=[],roomGroups=new Map(),furnitureGroups=new Map(),doorGroups=new Map(),shutterGroups=new Map();
 const mat=(color,opts={})=>{const m=new THREE.MeshStandardMaterial({color,roughness:.78,...opts});resources.push(m);return m;};
 const surface=createSurfacePalette(resources);
 const skirtingFinish=surface('porcelain',DRY_PORCELAIN.color,{roughness:.6});
 const entryDoorFinish=surface('door','#454a4e'),doorFinish=surface('door','#f3f2ee'),doorFrame=surface('paint','#f3f2ee'),ceilingFinish=surface('plaster',CEILING_COLOR,{...CEILING_MATERIAL,side:THREE.FrontSide,shadowSide:THREE.DoubleSide}),offwhite=surface('paint','#efebe2'),oak=surface('wood','#ae8b61'),ink=mat('#35463d'),windowInk=mat('#343d3d',{metalness:.3,roughness:.5}),steel=mat('#a7b1ac',{metalness:.55,roughness:.35}),white=mat('#f0f0e8'),dark=mat('#29352f'),glass=mat('#f6faf8',{transparent:true,opacity:.12,roughness:.08,depthWrite:false}),linen=surface('fabric','#c5c5af'),clay=mat('#b58e75'),cap=mat('#c7c9bc');
 // Selecting a destination removes upper floors, but must not enable wall cuts.
 const wallCutaway=settings.cutaway===true&&mode!=='walk'&&(mode==='building'?settings.buildingLevel===0:mode==='unit'?parseDestination(settings.tourDestination).floor===0:true);
 const wallHeight=wallCutaway?.86:HOUSE.height;
 function box(x,y,z,w,h,d,material,parent=group,data=null,round=0){
  const g=round&&material.userData?.surfaceKind==='fabric'?createSoftGeometry(w,h,d,{kind:h<.09?'duvet':'cushion',radius:round}):round?new RoundedBoxGeometry(w,h,d,2,Math.min(round,w/5,h/5,d/5)):new THREE.BoxGeometry(w,h,d);metricSurfaceUVs(g,[x,y,z]);resources.push(g);const m=new THREE.Mesh(g,material);m.position.set(x,y,z);m.castShadow=m.receiveShadow=true;if(data)m.userData={...data};parent.add(m);if(data?.action||data?.blockPick)picks.push(m);return m;
 }
 function glazing(id,y,width,height,parent,data=null){
  const double=DOUBLE_GLAZED_IDS.includes(id),material=double?mat('#f6faf8',{transparent:true,opacity:.075,roughness:.08,depthWrite:false}):glass;
  for(const z of double?[-.007,.007]:[0]){const pane=box(0,y,z,width,height,.004,material,parent,data);pane.castShadow=false;pane.userData.glazing=double?'double':'single';pane.userData.openingId=id;}
 }
 function cylinder(x,y,z,r,h,material,parent=group,data=null){const g=new THREE.CylinderGeometry(r,r,h,32);metricSurfaceUVs(g,[x,y,z]);resources.push(g);const m=new THREE.Mesh(g,material);m.position.set(x,y,z);m.castShadow=true;if(data)m.userData={...data};parent.add(m);if(data?.action)picks.push(m);return m;}
 function sphere(x,y,z,r,material,parent=group,scale=[1,1,1]){const g=new THREE.SphereGeometry(r,16,10);metricSurfaceUVs(g,[x,y,z]);resources.push(g);const m=new THREE.Mesh(g,material);m.position.set(x,y,z);m.scale.set(...scale);parent.add(m);m.castShadow=true;return m;}
 function floor(poly,material,y=0,parent=group,data=null,cutout=null){
  const shape=new THREE.Shape(poly.map(([x,z])=>new THREE.Vector2(x,z)));
  if(cutout)shape.holes.push(new THREE.Path(cutout.map(([x,z])=>new THREE.Vector2(x,z))));
  shape.closePath();const g=new THREE.ShapeGeometry(shape);g.rotateX(Math.PI/2);metricSurfaceUVs(g);resources.push(g);const m=new THREE.Mesh(g,material);m.material.side=THREE.DoubleSide;m.position.y=y;m.receiveShadow=true;if(data)m.userData={...data};parent.add(m);if(data?.action)picks.push(m);return m;}
 function lines(points,color='#a4a293',opacity=.3,parent=group){const g=new THREE.BufferGeometry().setFromPoints(points.map(p=>new THREE.Vector3(...p)));resources.push(g);const m=new THREE.LineBasicMaterial({color,transparent:true,opacity});resources.push(m);parent.add(new THREE.LineSegments(g,m));}
 function plant(x,z,size=1,parent=group){const model=instantiateCompleteFurniture('plant',{w:.6*size,h:1.35*size,d:.64*size});model.position.set(x,0,z);parent.add(model);}
 function roomMaterial(id){const value=settings.rooms[id]||settings.rooms.living;return value?.wall==='ordered-mona'?INTERIOR_WHITE:HOME_FINISHES.find(f=>f.id===value?.wall)?.color||INTERIOR_WHITE;}
 const showerGlass=createArchitecturalGlass(resources,{mobile:settings.xr===true||globalThis.matchMedia?.('(pointer: coarse)').matches===true});
 const green=installLawnShading(surface('grass','#90a17b'));floor(PLOT,green,-.035);floor(PUBLIC_ENTRY,surface('cement','#b9b9af'),-.01);floor(HOUSE_OUTLINE,mat('#d8d3c5'),-.001);
 // Keep the apartment datum outside the kitchen. The surveyed kitchen
 // ceiling is 30 mm higher, so the top trim must not pass through the roof.
 if(mode==='walk'||!settings.cutaway){
  const visible=mode==='walk',poly=ROOMS.find(r=>r.id==='kitchen').polygon,top=R.ceiling/1000;
  const finish=visible?ceilingFinish:new THREE.MeshBasicMaterial({colorWrite:false,depthWrite:false,transparent:true,opacity:0});
  if(!visible)resources.push(finish);
  const main=floor(HOUSE_OUTLINE,finish,HOUSE.height,group,null,poly);
  const kitchen=floor(poly,finish,top);
  if(visible)finish.side=THREE.FrontSide;
  for(const item of [main,kitchen]){
   item.castShadow=true;
   item.userData.part=visible?'illustrative-ceiling':'solar-ceiling-occluder';
  }
  kitchen.userData.roomId='kitchen';
  for(let i=0;i<poly.length;i++){
   const [x,z]=poly[i],[x2,z2]=poly[(i+1)%poly.length];
   box((x+x2)/2,(top+HOUSE.height)/2,(z+z2)/2,Math.abs(x-x2)||.004,
    top-HOUSE.height,Math.abs(z-z2)||.004,finish,group,{part:'kitchen-ceiling-return'});
  }
 }

 function roomFloor(room,poly,parent,data){
  // The finished kitchen tile is the production height datum. Keep the
  // foundation below it and the other rooms at their original finish level.
  const finishY=room.id==='kitchen'?0:.008,guideY=finishY+.001;
  const f=FLOOR_FINISHES.find(f=>f.id===settings.rooms[room.id]?.floor)||FLOOR_FINISHES[0],kind=f.id==='oak'?'wood':f.id==='ordered-wet'?'cement':f.id==='ordered-terrace'?'terrace':'porcelain',m=floor(poly,surface(kind,f.color,{productId:f.productId}),finishY,parent,data);m.userData.navigationSurface=true;m.userData.floorFinish=f.id;m.userData.tile=f.tile||null;m.userData.productId=f.productId;
  // Ordered floors shade millimetre-width joints directly on the surface.
  // Keep screen-space guide lines only for the optional trial finishes.
  if(m.material.userData.floorRendering)return;
  const b=polygonBounds(poly),pts=[],sx=f.tile?.[0]||(f.id==='oak'?.16:.8),sz=f.tile?.[1]||.8;
  // Both existing and added paving use the same world-origin tile grid.
  for(let x=Math.ceil(b.minX/sx)*sx;x<b.maxX;x+=sx)for(let z=b.minZ;z<b.maxZ;z+=.08){if(insidePolygon([x,z+.04],poly))pts.push([x,guideY,z],[x,guideY,Math.min(z+.08,b.maxZ)]);}
  if(f.id!=='oak')for(let z=Math.ceil(b.minZ/sz)*sz;z<b.maxZ;z+=sz)for(let x=b.minX;x<b.maxX;x+=.08){if(insidePolygon([x+.04,z],poly))pts.push([x,guideY,z],[Math.min(x+.08,b.maxX),guideY,z]);}
  lines(pts,f.id==='oak'?'#7b674d':'#8c9188',f.productId?.includes('floor')?.32:.23,parent);
 }
 for(const room of ROOMS){if(room.kind==='garden')continue;const p=new THREE.Group();p.userData.roomId=room.id;group.add(p);roomGroups.set(room.id,p);roomFloor(room,room.polygon,p,{action:'room',roomId:room.id});}
 const gardenGroups=buildGardenArchitecture({group,box,mat,surface,settings,mode}),pavingGroup=new THREE.Group();
 pavingGroup.userData={buildingId:'garden-paving',planned:true,dimensionsInferred:true};roomGroups.get('terrace').add(pavingGroup);gardenGroups.set('garden-paving',pavingGroup);
 roomFloor(ROOMS.find(r=>r.id==='terrace'),GARDEN_LAYOUT.paving,pavingGroup,{action:'building',buildingId:'garden-paving',roomId:'terrace'});
 for(const [id,p] of buildServiceYard({group,box,cylinder,floor,lines,mat,surface,resources,motions,settings,mode}))gardenGroups.set(id,p);
 for(const [id,p] of buildExteriorDetails({group,box,cylinder,floor,lines,mat,surface,resources,settings,mode}))gardenGroups.set(id,p);
 for(const def of GARDEN_PLANTS){const p=new THREE.Group();p.userData.plantId=def.id;group.add(p);plant(def.position[0],def.position[1],def.size,p);}
 // One construction opening per host door; a secondary leaf shares its hole.
 // Opening heights follow the RG/RG1 table, while sill/ceiling heights are assumed.
 const claddingRows=[],beltRows=[],facadeStone=surface('limestone',FACADE_COLOR,{roughness:FACADE_ROUGHNESS}),beltMaterial=surface('cement','#b1aba1',{roughness:.95});installStoneCourses(facadeStone);
 for(const w of CONSTRUCTION_WALLS){const vertical=Math.abs(w.a[0]-w.b[0])<.001,lo=vertical?w.a[1]:w.a[0],hi=vertical?w.b[1]:w.b[0],holes=[...DOORS.filter(d=>!d.hostDoorId),...WINDOWS].filter(o=>o.wallId===w.id).sort((a,b)=>a.start-b.start);
  const vertexCuts=ROOMS.filter(r=>!['garden','outdoor'].includes(r.kind)).flatMap(r=>r.polygon).filter(p=>Math.abs(p[vertical?0:1]-w.a[vertical?0:1])<.45).map(p=>p[vertical?1:0]);
  const segment=(a,b,bottom,height)=>{if(b-a<.002||height<.002)return;const cuts=[...new Set([a,b,...vertexCuts.filter(n=>n>a+.002&&n<b-.002)])].sort((a,b)=>a-b);
   for(let i=0;i<cuts.length-1;i++){const aa=cuts[i],bb=cuts[i+1],mid=vertical?[w.a[0],(aa+bb)/2]:[(aa+bb)/2,w.a[1]],regions=[roomAt([mid[0]+(vertical?.21:0),mid[1]+(vertical?0:.21)]),roomAt([mid[0]-(vertical?.21:0),mid[1]-(vertical?0:.21)])],m1=installWallCavity(surface('plaster',roomMaterial(regions[0])),{height:HOUSE.height,skirting:0}),m2=installWallCavity(surface('plaster',roomMaterial(regions[1])),{height:HOUSE.height,skirting:0}),mats=[m1,m2,cap,cap,m1,m2];
    const facade=facadeStone,faces=wallExteriorFaces({margin:.24,centre:mid,normal:vertical?[1,0]:[0,1],thickness:w.thickness,length:bb-aa,splitReturns:true,inside:groundBuildingContains,positiveFace:vertical?0:4,negativeFace:vertical?1:5}),wallMaterials=faces?wallFaceMaterials(mats,facade,faces):mats;
    const mesh=vertical?box(w.a[0],bottom+height/2,(aa+bb)/2,w.thickness,height,bb-aa,wallMaterials,group,{blockPick:true,wallId:w.id}):box((aa+bb)/2,bottom+height/2,w.a[1],bb-aa,height,w.thickness,wallMaterials,group,{blockPick:true,wallId:w.id});mesh.userData.part='architectural-wall';if(faces){const returns=splitWallReturnGeometry(mesh.geometry,{vertical});resources.push(returns);mesh.geometry=returns;}
    if(faces){const skin=facadeSkinRows([mid[0],bottom+height/2,mid[1],vertical?w.thickness:bb-aa,height,vertical?bb-aa:w.thickness],faces,{vertical,positiveFace:vertical?0:4,negativeFace:vertical?1:5});claddingRows.push(...skin.skin);beltRows.push(...skin.belt);}
    for(let side=0;side<2;side++){const sign=side?-1:1,rr=settings.rooms[regions[side]],normal=w.a[vertical?0:1]+sign*(w.thickness/2+.004);
     if(rr?.wall==='ordered-mona'&&roomHasOrderedCladding(regions[side])){
      const top=Math.min(bottom+height,claddingHeight(regions[side]));
      if(top>bottom){const tileMat=surface('cement',HOME_FINISHES.find(f=>f.id==='ordered-mona').color,{productId:'wet-wall'}),data={blockPick:true,wallId:w.id,roomId:regions[side],wallTile:[.75,.25],wallTileHeight:claddingHeight(regions[side]),productId:'wet-wall'};vertical?box(normal,(bottom+top)/2,(aa+bb)/2,.006,top-bottom,bb-aa,tileMat,group,data):box((aa+bb)/2,(bottom+top)/2,normal,bb-aa,top-bottom,.006,tileMat,group,data);
       const pts=[],at=(axis,y)=>vertical?[normal+sign*.004,y,axis]:[axis,y,normal+sign*.004];for(let y=Math.ceil(bottom/.25)*.25;y<top;y+=.25)pts.push(at(aa,y),at(bb,y));for(let q=Math.ceil(aa/.75)*.75;q<bb;q+=.75)pts.push(at(q,bottom),at(q,top));lines(pts,'#858d83',.3);
      }
     }
     if(bottom===0&&rr?.floor==='ordered-white'){const trim=vertical?box(normal,.035,(aa+bb)/2,.014,.07,bb-aa,skirtingFinish):box((aa+bb)/2,.035,normal,bb-aa,.07,.014,skirtingFinish);trim.userData.productId='skirting';}
    }
   }
  };

  let at=lo;for(const o of holes){segment(at,o.start,0,wallHeight);if(o.sill)segment(o.start,o.end,0,Math.min(o.sill,wallHeight));if(o.sill+o.height<wallHeight)segment(o.start,o.end,o.sill+o.height,wallHeight-o.sill-o.height);at=o.end;}segment(at,hi,0,wallHeight);
 }
 appendFacadeVeneers(group,claddingRows,facadeStone,resources);
 for(const o of WINDOWS){const [x,z]=openingPoint(o),height=Math.min(o.height,wallHeight-o.sill);if(height<=0)continue;const p=new THREE.Group();p.position.set(x,o.sill,z);p.rotation.y=o.vertical?Math.PI/2:0;group.add(p);
  p.userData.windowId=o.id;p.userData.schedule=o.schedule;
  const frameInk=ROOM_WINDOW_IDS.includes(o.id)?mat(ROOM_WINDOW_COLOR,{metalness:.3,roughness:.5}):windowInk;
  const sliding=o.operation==='sliding'||o.id==='safe-window';
  if(sliding)for(let i=0;i<2;i++){
   const sash=new THREE.Group();sash.position.set((i?1:-1)*o.width/4,0,(i?1:-1)*.019);sash.userData.part='window-sash';p.add(sash);
   glazing(o.id,height/2,o.width/2-.045,height-.06,sash);
   for(const xx of [-o.width/4,o.width/4])box(xx,height/2,0,.028,height,.035,frameInk,sash);
   for(const yy of [.015,height-.015])box(0,yy,0,o.width/2,.03,.035,frameInk,sash);
   box((i?-1:1)*(o.width/4-.04),height*.48,.023,.016,.14,.015,frameInk,sash);
  }else glazing(o.id,height/2,o.width-.05,height-.06,p);
  for(const xx of [-o.width/2,o.width/2])box(xx,height/2,0,.035,height,.085,frameInk,p);
  for(const yy of [0,height]){const rail=box(0,yy,0,o.width,.035,.085,frameInk,p);rail.userData.part=yy?'window-head':'window-sill';}
  box(0,-.03,0,o.width+.1,.04,.21,offwhite,p);
  if(ROOM_WINDOW_IDS.includes(o.id)){const inset=WALLS.find(w=>w.id===o.wallId).thickness/2-.035;for(const child of p.children)child.position.z+=o.vertical?inset:-inset;}
  if(o.id==='safe-window'){
   // The video places both dark sash tracks near the inside face of the thick reveal.
   const reveal=WALLS.find(w=>w.id===o.wallId).thickness/2-.035;
   for(const child of p.children)child.position.z-=reveal;
   p.userData.appearanceSource='safe-room-video';
   const wall=WALLS.find(w=>w.id===o.wallId),slats=new THREE.Group();slats.position.z=wall.thickness/2+.055;slats.userData.part='photo-exterior-slats';p.add(slats);
   for(let y=.07;y<height-.03;y+=.095){const blade=box(0,y,0,o.width-.055,.033,.065,windowInk,slats);blade.rotation.x=-.35;}
   for(const xx of [-o.width/2+.025,o.width/2-.025])box(xx,height/2,0,.03,height,.07,windowInk,slats);
  }
 }
 for(const d of DOORS){const [x,z]=openingPoint(d),p=new THREE.Group();p.position.set(x+(d.vertical?d.faceOffset||0:0),0,z+(d.vertical?0:d.faceOffset||0));p.rotation.y=d.vertical?-Math.PI/2:0;p.userData.doorId=d.id;group.add(p);doorGroups.set(d.id,p);
  const h=Math.min(d.height,wallHeight),isOpen=settings.openDoors.includes(d.id),data={action:'door',doorId:d.id};
  const frameGeometry=doorFrameGeometry({width:d.width,height:h,depth:CONSTRUCTION_WALLS.find(w=>w.id===d.wallId)?.thickness||.12,cut:h<d.height}),frameMesh=new THREE.Mesh(frameGeometry,d.id.startsWith('safe')?surface('paint','#f2f1ec'):doorFrame);resources.push(frameGeometry);frameMesh.userData={...data,part:'door-frame',frameProfile:'stepped',tourNonPhysical:true};frameMesh.castShadow=frameMesh.receiveShadow=true;p.add(frameMesh);picks.push(frameMesh);
  if(d.type==='slider'){
   for(let i=0;i<2;i++){const leaf=new THREE.Group(),closed=-d.width/4+i*d.width/2;leaf.position.x=i?closed:(isOpen?d.width/4:closed);p.add(leaf);if(!i)motions.push({id:`door:${d.id}`,object:leaf,property:'x',axis:'position',target:leaf.position.x,closedTarget:-d.width/4,openTarget:d.width/4});
    glazing(d.id,h/2,d.width/2-.025,h,leaf,data);for(const xx of [-d.width/4,d.width/4])box(xx,h/2,.008,.025,h,.04,ink,leaf,data);for(const yy of [.015,h-.015])box(0,yy,.008,d.width/2,.025,.04,ink,leaf,data);box(-d.width/4+.07,h*.48,.04,.018,.22,.02,ink,leaf,data);
   }
  }else{
   const sign=d.hinge==='end'?-1:1,pivot=new THREE.Group(),openTarget=(d.swing||-1)*Math.PI*.48;pivot.position.x=-sign*d.width/2;pivot.rotation.y=isOpen?openTarget:0;p.add(pivot);motions.push({id:`door:${d.id}`,object:pivot,property:'y',axis:'rotation',target:pivot.rotation.y,openTarget});
   box(sign*d.width/2,h/2,0,d.width-.045,h-.025,d.id==='safe'?.065:.035,d.id.startsWith('safe')?surface('door','#f2f1ec',{metalness:d.material==='steel'?.15:0}):d.id==='entry'?entryDoorFinish:d.material==='steel'?surface('door',d.id==='service-exit'?'#3e4946':'#b4bbb2',{metalness:.25}):doorFinish,pivot,data,.009);for(const side of [-1,1]){box(sign*(d.width-.12),h*.48,side*.025,.028,.16,.012,steel,pivot,data);box(sign*(d.width-.15),h*.48+.012,side*.047,.105,.018,.022,steel,pivot,data);}
  }
 }
 // Curtain outside the glass; the photographed dark access cover faces inside.
 // The kitchen's cover is concealed by the observed HVAC bulkhead.
 for(const s of SHUTTERS){const o=s.opening,w=WALLS.find(w=>w.id===o.wallId),height=Math.min(o.height,wallHeight-o.sill);if(height<=0)continue;
  const [x,z]=openingPoint(o),p=new THREE.Group(),outside=o.vertical?-1:1;p.position.set(x+(o.vertical?outside*(w.thickness/2+.04):0),o.sill,z+(o.vertical?0:outside*(w.thickness/2+.04)));p.rotation.y=o.vertical?Math.PI/2:0;p.userData.shutterId=s.id;group.add(p);shutterGroups.set(s.id,p);
  const data={action:'shutter',shutterId:s.id},shutterMat=mat('#b9bcb0',{metalness:.35,roughness:.65});
  const cover=SHUTTER_COVERS[s.id];if(cover){
   const c=new THREE.Group(),inside=o.vertical?1:-1;c.position.set(x,o.sill,z);c.rotation.y=o.vertical?Math.PI/2:0;c.userData={shutterCoverId:s.id,source:cover.source||'site-photos',page:cover.page,dimensionsInferred:true};group.add(c);
   const zz=inside*(w.thickness/2+.026);box(0,height+cover.height/2,zz,o.width+.07,cover.height,.045,cover.color?mat(cover.color):windowInk,c,data);
   box(0,height+cover.height/2,zz+inside*.025,o.width+.025,cover.height-.035,.007,mat('#404949'),c,data);
  }
  const curtain=new THREE.Group();curtain.position.y=height;curtain.scale.y=settings.closedShutters?.includes(s.id)?1:.015;p.add(curtain);motions.push({id:`shutter:${s.id}`,object:curtain,axis:'scale',property:'y',target:curtain.scale.y,closedTarget:.015,openTarget:1});
  box(0,-height/2,0,o.width-.025,height,.025,shutterMat,curtain,data);
  for(let y=.04;y<height;y+=.055)box(0,-y,.015,o.width-.028,.004,.005,ink,curtain,data);
  for(const xx of [-o.width/2,o.width/2])box(xx,height/2,0,.025,height,.04,shutterMat,p,data);
 }
 const buildingGroups=buildObservedArchitecture({group,box,cylinder,mat,surface,resources,wallHeight});
 for(const [id,p] of buildEntranceServices({group,box,cylinder,floor,mat,resources,motions,picks,settings,mode}))buildingGroups.set(id,p);
 for(const p of buildingGroups.values())if(p.userData.pickMeshes){picks.push(...p.userData.pickMeshes);delete p.userData.pickMeshes;}
 // Room furniture is illustrative and editable through room finishes; it never
 // changes a wall, opening or the plan outline.
 const openParts=new Set(settings.openParts);
 function cabinet(f,p,wood){
  if(f.kind==='vanity'){
   const {w,d}=f,bottom=f.bottom,top=f.h-.035,h=top-bottom,body={action:'furniture',furnitureId:f.id,part:'vanity-carcass'};p.userData={...p.userData,wallHung:true,storage:f.storage,cataloguePage:f.cataloguePage};
   for(const x of [-w/2+.009,w/2-.009])box(x,bottom+h/2,0,.018,h,d,wood,p,body);
   box(0,bottom+.009,0,w-.036,.018,d,wood,p,body);box(0,bottom+h/2,-d/2+.006,w-.036,h,.012,offwhite,p,body);
   if(f.storage==='drawers')for(let i=0;i<2;i++){
    const id=`${f.id}:drawer-${i}`,drawer=new THREE.Group(),yy=top-(i+.5)*h/2,data={action:'part',partId:id,furnitureId:f.id};drawer.position.z=openParts.has(id)?.31:0;p.add(drawer);motions.push({id,object:drawer,property:'z',axis:'position',target:drawer.position.z,closedTarget:0,openTarget:.31});
    box(0,yy-.006,d/2-.003,w-.042,h/2-.018,.02,wood,drawer,data,.004);
    box(0,yy+h/4-.012,d/2-.012,w-.065,.013,.012,mat('#b6bab4'),drawer,data);
    box(0,yy+h/4-.023,d/2+.001,w-.056,.011,.014,wood,drawer,data,.003);
    box(0,yy-h/4+.025,.012,w-.08,.014,d-.06,offwhite,drawer,data);
    for(const x of [-w/2+.035,w/2-.035])box(x,yy,.01,.014,h/2-.06,d-.07,offwhite,drawer,data);
   }else{
    box(0,bottom+h*.46,0,w-.045,.018,d-.05,offwhite,p,body);
    for(let i=0;i<2;i++){
     const id=`${f.id}:${i?'right':'left'}`,pivot=new THREE.Group(),sign=i?-1:1,data={action:'part',partId:id,furnitureId:f.id};pivot.position.set(i?w/2-.02:-w/2+.02,bottom,d/2-.003);pivot.rotation.y=openParts.has(id)?(i?1:-1)*Math.PI*.46:0;p.add(pivot);motions.push({id,object:pivot,property:'y',axis:'rotation',target:pivot.rotation.y,closedTarget:0,openTarget:(i?1:-1)*Math.PI*.46});
     box(sign*(w/4-.01),h/2,0,w/2-.024,h-.012,.02,wood,pivot,data,.004);box(sign*(w/2-.05),h-.028,-.006,.035,.025,.012,mat('#b6bab4'),pivot,data);
    }
   }
   return;
  }
  const w=f.w,d=f.d,h=f.h,isWardrobe=['wardrobe','office-cabinet'].includes(f.kind),low=isWardrobe?.42:0;
  for(const x of [-w/2+.012,w/2-.012])box(x,h/2,0,.024,h,d,wood,p,{action:'furniture',furnitureId:f.id});
  box(0,h/2,-d/2+.012,w-.048,h-.048,.024,offwhite,p);for(const yy of [.035,h-.012])box(0,yy,0,w-.048,.024,d-.024,wood,p);
  if(f.kind==='console'){
   for(let i=0;i<3;i++){const key=`${f.id}:drawer-${i}`,drawer=new THREE.Group();drawer.position.set(-w/2+w/6+i*w/3,0,openParts.has(key)?.34:0);p.add(drawer);motions.push({id:key,object:drawer,property:'z',axis:'position',target:drawer.position.z,closedTarget:0,openTarget:.34});const data={action:'part',partId:key,furnitureId:f.id};box(0,h/2,d/2,w/3-.01,h-.06,.025,wood,drawer,data);box(0,.08,0,w/3-.06,.025,d-.07,offwhite,drawer,data);for(const xx of [-w/6+.035,w/6-.035])box(xx,h/2,0,.018,h-.12,d-.05,offwhite,drawer,data);}
   return;
  }
  for(let i=0;i<2;i++){const key=`${f.id}:${i?'right':'left'}`,pivot=new THREE.Group();pivot.position.set(i?w/2:-w/2,low,d/2);pivot.rotation.y=openParts.has(key)?(i?1:-1)*Math.PI*.46:0;p.add(pivot);motions.push({id:key,object:pivot,property:'y',axis:'rotation',target:pivot.rotation.y,closedTarget:0,openTarget:(i?1:-1)*Math.PI*.46});const sign=i?-1:1,data={action:'part',partId:key,furnitureId:f.id};box(sign*w/4,(h-low)/2,0,w/2-.006,h-low-.02,.022,wood,pivot,data);box(sign*(w/2-.07),(h-low)/2,.025,.012,.2,.02,ink,pivot,data);}
  if(isWardrobe){
   box(0,.45,0,w-.06,.018,d-.05,offwhite,p);box(0,(h+.45)/2,0,.018,h-.45,d-.05,wood,p);
   for(const y of [.95,1.4,1.85])box(w/4,y,0,w/2-.04,.018,d-.05,offwhite,p);
   const rail=cylinder(-w/4,h-.25,0,.013,w/2-.08,steel,p);rail.rotation.z=Math.PI/2;
   for(let i=0;i<5;i++){const x=-w/2+.1+(w/2-.2)*i/4;if(f.kind==='office-cabinet')box(x,1.03,.03,.08,.32,.27,i%2?linen:clay,p,null,.005);else box(x,h-.63,.015,.065,.57,.33,i%2?linen:clay,p,null,.015);}
   for(let i=0;i<2;i++){const key=`${f.id}:drawer-${i}`,drawer=new THREE.Group();drawer.position.z=openParts.has(key)?.36:0;p.add(drawer);motions.push({id:key,object:drawer,property:'z',axis:'position',target:drawer.position.z,closedTarget:0,openTarget:.36});const y=.32-i*.2,data={action:'part',partId:key,furnitureId:f.id};box(0,y,d/2,w-.05,.185,.024,wood,drawer,data);box(0,y-.07,0,w-.07,.018,d-.03,offwhite,drawer,data);for(const xx of [-w/2+.045,w/2-.045])box(xx,y,0,.02,.16,d-.03,wood,drawer,data);}
  }else box(0,h/2,0,w-.05,.018,d-.05,offwhite,p);
 }
 function tap(p,x,y,z){const faucet=instantiateCompleteFurniture('faucet',{w:.075,h:.19,d:.145,data:{productId:'basin-tap'}});faucet.position.set(x,y,z+.055);p.add(faucet);}
 function mirror(p,w,y,z){if(mode==='walk'&&['bathroom','ensuite'].includes(selectedRoom)){const active=furnitureForSettings(settings).find(f=>f.roomId===selectedRoom&&f.kind==='vanity');if(active&&p.userData.furnitureId===active.id){RectAreaLightUniformsLib.init();const light=new THREE.RectAreaLight('#fff5e8',1.3,w,.6);light.position.set(0,y,z-.003);light.lookAt(0,y,z-.3);light.userData={fixtureLight:true,part:'bath-mirror-area-light'};p.add(light);}}box(0,y,z,w,.68,.025,steel,p);const m=box(0,y,z+.015,w-.025,.655,.008,mat('#dedfdd',{metalness:1,roughness:.06}),p);m.userData.productId='mirror';m.userData.mirrorSurface=true;const rim=mat('#f4f1e9',{emissive:'#fff5df',emissiveIntensity:.6});for(const x of [-w/2+.006,w/2-.006])box(x,y,z+.011,.012,.65,.008,rim,p);}
 function bathFittings(p,x,z,overhead){
  // Four-way family is known, exact cover is unresolved; keep ordered chrome.
  const y=1.05,railX=x+.17;cylinder(railX,1.39,z+.055,.012,.75,steel,p).userData.productId='hand-shower';
  for(const h of [1.03,1.75]){const mount=cylinder(railX,h,z+.025,.023,.05,steel,p);mount.rotation.x=Math.PI/2;mount.userData.productId='hand-shower';}
  const mix=cylinder(x,y,z+.018,.065,.025,steel,p);mix.rotation.x=Math.PI/2;mix.userData={productId:'bath-mixer',variantInferred:true};box(x,y-.025,z+.045,.022,.07,.018,steel,p,null,.004);
  const diverter=cylinder(x,y+.047,z+.044,.014,.027,steel,p);diverter.rotation.x=Math.PI/2;diverter.userData={productId:'bath-mixer',part:'four-way-diverter'};
  const outlet=cylinder(x+.11,y-.13,z+.026,.025,.035,steel,p);outlet.rotation.x=Math.PI/2;outlet.userData.productId='hand-shower';
  box(railX,1.53,z+.071,.045,.032,.06,steel,p,null,.006);const hand=cylinder(railX,1.64,z+.115,.035,.015,steel,p);hand.rotation.x=Math.PI/2+.15;box(railX,1.55,z+.105,.02,.15,.025,steel,p,null,.007);
  const curve=new THREE.CatmullRomCurve3([new THREE.Vector3(x+.11,y-.13,z+.055),new THREE.Vector3(x+.16,.64,z+.11),new THREE.Vector3(railX+.15,.93,z+.17),new THREE.Vector3(railX,1.48,z+.11)]),geo=new THREE.TubeGeometry(curve,32,.006,8,false);resources.push(geo);const hose=new THREE.Mesh(geo,steel);hose.userData.productId='hand-shower';p.add(hose);
  if(overhead){const arm=cylinder(x,2.09,z+.175,.012,.35,steel,p);arm.rotation.x=Math.PI/2;arm.userData={productId:'shower-head',part:'round-wall-arm',length:.35,cataloguePage:38};cylinder(x,2.06,z+.35,.012,.06,steel,p);const head=cylinder(x,2.025,z+.35,.1,.015,steel,p);head.userData={productId:'shower-head',diameter:.2,finish:'chrome',source:'harash'};}
  else box(x,y-.15,z+.12,.10,.024,.21,steel,p,null,.006);
 }
 function furnish(f){const p=new THREE.Group();p.position.set(f.position[0],0,f.position[1]);p.rotation.y=f.rotation;p.userData.furnitureId=f.id;group.add(p);furnitureGroups.set(f.id,p);const choice=settings.rooms[f.roomId]?.wood,wood=f.ordered?surface('paint','#f0f0e8'):choice==='white'?offwhite:choice==='dark'?surface('wood','#625d4e'):oak,data={action:'furniture',furnitureId:f.id};
  if(['bed','sofa','coffee','desk','dining','office-chair','tv'].includes(f.kind)){
   const kind=f.kind==='bed'?(f.w>1.3?'bed-double':'bed-single'):f.kind,height=f.kind==='bed'?(f.headboardHeight||.85)+.185:f.kind==='sofa'?.95:f.kind==='office-chair'?1.05:f.kind==='tv'?f.h:f.h+.03,model=instantiateCompleteFurniture(kind,{w:f.kind==='bed'?f.w+.08:f.w,h:height,d:f.kind==='bed'?f.d+.065:f.d,data:{...data,...(f.kind==='bed'?{mattressDimensions:[f.w,f.d]}:{})}});if(f.kind==='bed'){model.position.z=-.0025;if(f.userDimensions)p.scale.y=f.h/FURNITURE.find(item=>item.id===f.id).h;}if(f.kind==='tv')model.position.y=1.5-f.h/2;p.add(model);
   if(f.kind==='bed'&&f.w>1.3&&f.nightstands!==false)for(const x of [-f.w/2-.21,f.w/2+.21]){const table=instantiateCompleteFurniture('nightstand',{w:.35,h:.5,d:.4,data});table.position.set(x,0,-f.d/2+.27);p.add(table);cylinder(x,.57,-f.d/2+.27,.09,.1,offwhite,p);}
   if(f.kind==='desk'){const monitor=instantiateCompleteFurniture('tv',{w:.55,h:.48,d:.18,data});monitor.position.set(0,f.h,-f.d*.24);p.add(monitor);box(0,f.h+.04,.13,.36,.018,.12,ink,p);}
   if(f.kind==='dining')for(const z of [-f.d/2-.37,f.d/2+.37])for(const x of [-f.w*.28,f.w*.28]){const chair=instantiateCompleteFurniture('dining-chair',{w:.42,h:.96,d:.48,data});chair.position.set(x,0,z);chair.rotation.y=z>0?Math.PI:0;p.add(chair);}
  }else if(['wardrobe','office-cabinet','console','vanity'].includes(f.kind)){
   cabinet(f,p,wood);if(f.kind==='console'){const tv=instantiateCompleteFurniture('tv',{w:1.45,h:.85,d:.20,data});tv.position.set(0,.65,-.1);p.add(tv);}
   if(f.kind==='vanity'){p.add(createCeramicBowl(resources,{productId:f.id,w:f.w,d:f.d,top:f.h,depth:.14,innerW:.51,innerD:.285,innerZ:.036,radius:.009,innerRadius:.035,lowerScale:.94,tapHole:[0,-f.d*.34]}));tap(p,0,f.h,-f.d*.34);mirror(p,.8,1.55,-f.d/2-.006);}

  }else if(f.kind==='wall-toilet'){
   p.add(createSkyToilet(resources,f));box(0,.33,-f.d/2+.032,.27,.24,.064,white,p,data,.014);box(0,1.02,-f.d/2-.008,.21,.14,.014,steel,p,data,.008);for(const [x,r] of [[-.035,.026],[.04,.019]]){const b=cylinder(x,1.02,-f.d/2+.004,r,.009,offwhite,p);b.rotation.x=Math.PI/2;}
  }else if(f.kind==='wall-basin'){
   p.add(createCeramicBowl(resources,{productId:'guest-basin',w:f.w,d:f.d,top:f.h,depth:.115,innerW:f.w-.045,innerD:f.d-.10,innerZ:.034,radius:.009,innerRadius:.018,lowerScale:.94,tapHole:[0,-f.d*.34]}));tap(p,0,f.h,-f.d*.34);cylinder(0,f.h-.22,.015,.017,.2,steel,p,data);cylinder(0,f.h-.29,.015,.025,.08,steel,p,data);box(0,f.h-.29,-.06,.034,.035,.15,steel,p);
  }else if(f.kind==='tub'){
   p.add(createCeramicBowl(resources,{productId:'tub',w:f.w,d:f.d,top:f.h,depth:.43,innerW:f.w-.16,innerD:f.d-.14,innerZ:0,radius:.014,innerRadius:.03,lowerScale:.98,drainX:-f.w/2+.22,drainZ:0}));for(const z of [-f.d/2+.013,f.d/2-.013])box(0,.08,z,f.w-.025,.14,.026,white,p,data,.006);bathFittings(p,-f.w/2+.25,-f.d/2-.012,false);
  }else if(f.kind==='shower'){
   const patch=floor([[-.4,-.4],[.4,-.4],[.4,.4],[-.4,.4]],surface('cement','#999d99',{productId:'shower-floor'}),.012,p);patch.userData.productId='shower-floor';patch.userData.tile=[.33,.3];bathFittings(p,-.18,-f.d/2-.01,true);box(f.w/2-.01,1.02,0,.008,2,f.d,showerGlass,p);
  }else if(f.kind==='outdoor-kitchen'){
   buildOutdoorKitchen({f,parent:p,box,cylinder,mat,resources,motions,picks,settings});
  }else if(f.kind==='washer'){
   box(0,.43,0,.59,.85,.59,white,p,data,.015);box(0,.73,.303,.54,.12,.012,mat('#d8dcd7'),p);const m=cylinder(0,.39,.306,.205,.018,dark,p);m.rotation.x=Math.PI/2;const n=cylinder(0,.39,.321,.145,.012,glass,p);n.rotation.x=Math.PI/2;box(.12,.75,.32,.13,.045,.008,dark,p);
  }
  p.traverse(o=>{if(o.isMesh){if(!o.userData.action)o.userData={...o.userData,action:'furniture',furnitureId:f.id};if(!picks.includes(o))picks.push(o);}});
 }
 if(settings.furniture){const items=furnitureForSettings(settings);items.forEach(furnish);const shadows=createContactShadows(resources);for(const f of items)if(!['shower','tv','wall-basin','wall-toilet'].includes(f.kind)){const shadow=shadows.mesh(f.w,f.d);shadow.position.set(f.position[0],.014,f.position[1]);shadow.rotation.y=f.rotation;roomGroups.get(f.roomId)?.add(shadow);}}
 // Kitchen proxy preserves the exact cabinet chains and island from the existing
 // simulator. Its dedicated route retains the complete detailed mechanisms.
 const kg=new THREE.Group();kg.position.set(KITCHEN_ANCHOR[0],0,KITCHEN_ANCHOR[1]);kg.rotation.y=Math.PI;group.add(kg);
 const baseChoice=MATERIALS.find(m=>m.id===kitchenSettings.base),upperChoice=MATERIALS.find(m=>m.id===kitchenSettings.upper),baseMat=surface(baseChoice?.wood?'wood':'paint',baseChoice?.color||'#e4e1d9',{interior:true}),upMat=surface(upperChoice?.wood?'wood':'paint',upperChoice?.color||'#e4e1d9',{interior:true}),topMat=surface('stone',STONES.find(m=>m.id===kitchenSettings.stone)?.color||'#d5cbb7',{interior:true}),kitchenData={action:'kitchen',roomId:'kitchen'};
 {
 // Closed walk geometry uses the production stations and front divisions.
 const slab=KR.stone/1000,topY=KR.worktop/1000,cy=(KR.plinth+KR.body/2)/1000;
 const detail=part=>({...kitchenData,part});
 const fronts=(m,axis,mid,faceZ)=>{
  const cuts=m.type==='drawers'||m.type==='hob'?DRAWER_PITCH:[KR.body];
  let y=KR.baseTop;
  for(const dy of cuts){
   y-=dy;
   const hh=(dy-4)/1000,w=(m.w-4)/1000;
   if(axis==='short')box(faceZ,(y+dy/2)/1000,mid,.018,hh,w,baseMat,kg,detail('return-front'));
   else box(mid,(y+dy/2)/1000,faceZ,w,hh,.018,baseMat,kg,detail('base-front'));
   if(cuts.length>1)box(mid,(y+dy-15)/1000,faceZ+(axis==='island'?-.011:.011),w-.036,.006,.004,dark,kg,kitchenData);
  }
 };
 for(const m of LONG){
  const x=(m.x+m.w/2)/1000,w=m.w/1000,h=m.h/1000;
  if(m.type==='panel'){box(x,(h+.12)/2,.305,w,h-.12,.61,baseMat,kg,kitchenData);continue;}
  box(x,.06,.27,w,.12,.51,dark,kg,detail('black-plinth'));
  if(m.type==='oven'){
   box(x,(h+.12)/2,.295,w,h-.12,.59,baseMat,kg,kitchenData);
   const a=OVEN.bottom/1000,b=a+OVEN.height/1000,c=b+OVEN.lift/1000;
   for(const [lo,hi] of [[.12,.42],[.42,a],[b,c],[c,h]])box(x,(lo+hi)/2,.6,w-.004,hi-lo-.004,.018,baseMat,kg,detail('oven-front'));
   box(x,(a+b)/2,.603,w-.008,b-a,.026,dark,kg,detail('oven-face'));
   box(x,b-.039,.618,w-.008,.074,.008,steel,kg,kitchenData);
   box(x,b-.12,.631,w-.12,.014,.02,steel,kg,kitchenData);
   box(m.x/1000-.0095,(h+topY-slab)/2,.305,.019,h-topY+slab,.61,baseMat,kg,kitchenData);
   continue;
  }
  if(m.type==='sink'){
   for(const sign of [-1,1])box(x+sign*(w/2-.009),cy,.295,.018,KR.body/1000,.59,baseMat,kg,kitchenData);
   for(const sign of [-1,1])box(x+sign*w/4,cy,.6,w/2-.004,(KR.body-4)/1000,.018,baseMat,kg,kitchenData);
   const vegas=createVegasSink(resources);vegas.position.set(x,topY,SINK.centerZ/1000);
   vegas.traverse(o=>{if(o.isMesh){o.userData={...o.userData,...kitchenData};picks.push(o);}});kg.add(vegas);
   const tap=createVeredKitchenTap(resources);tap.position.set(x,topY,SINK.tapZ/1000);
   tap.traverse(o=>{if(o.isMesh){o.userData={...o.userData,...kitchenData};picks.push(o);}});kg.add(tap);
  }else{
   box(x,cy,.295,w-.002,KR.body/1000,.59,baseMat,kg,kitchenData);
   fronts(m,'long',x,.6);
   if(m.type==='hob'){
    box(x,topY+.003,.31,.812,.006,.52,dark,kg,detail('home-hob'));
    for(let i=-2;i<=2;i++)box(x,.06+i*.008,.527,.2,.004,.004,steel,kg,detail('vent-slat'));
   }
  }
 }
 const lx=(COUNTER.long-KR.side)/1000,lz=(COUNTER.short-KR.side)/1000,depth=KR.counterDepth/1000;
 const shape=new THREE.Shape();shape.moveTo(0,0);shape.lineTo(lx,0);shape.lineTo(lx,depth);
 shape.lineTo(depth,depth);shape.lineTo(depth,lz);shape.lineTo(0,lz);shape.closePath();
 const sink=LONG.find(m=>m.type==='sink'),hob=LONG.find(m=>m.type==='hob'),hc=(hob.x+hob.w/2)/1000;
 shape.holes.push(vegasCutoutPath((sink.x+sink.w/2)/1000,SINK.centerZ/1000,.001));
 const cut=new THREE.Path();cut.moveTo(hc-.39,.06);cut.lineTo(hc-.39,.56);cut.lineTo(hc+.39,.56);cut.lineTo(hc+.39,.06);cut.closePath();shape.holes.push(cut);
 const geometry=new THREE.ExtrudeGeometry(shape,{depth:slab,bevelEnabled:false,curveSegments:12});
 geometry.rotateX(Math.PI/2);geometry.translate(0,topY,0);metricSurfaceUVs(geometry);resources.push(geometry);
 const top=new THREE.Mesh(geometry,topMat);top.userData=detail('home-sink-worktop');top.castShadow=top.receiveShadow=true;kg.add(top);picks.push(top);
 for(const m of SHORT){
  if(m.type==='corner')continue;
  const z=(m.z+m.w/2)/1000,w=m.w/1000,h=m.h/1000;
  if(m.type!=='fridge'&&m.type!=='pantry'){
   box(.27,.06,z,.51,.12,w,dark,kg,detail('black-plinth'));
   box(.295,cy,z,.59,KR.body/1000,w-.002,baseMat,kg,kitchenData);fronts(m,'short',z,.6);continue;
  }
  const fridge=m.type==='fridge',paint=fridge?upMat:baseMat;
  const top=R.top/1000,split=R.split/1000,upper=R.upperHeight/1000;
  const data=part=>({...kitchenData,part:m.type+'-'+part});
  box(.305,(h+top)/2,z,.61,h-top,w,paint,kg,data('ceiling-closure'));
  if(fridge){
   const bay=m.bayWidth/1000,mid=z+(w-bay)/2,clear=R.clearHeight/1000;
   box(.31,.975,mid,.62,1.65,.98,steel,kg,data('body'));
   box(.64,.975,mid,.04,1.65,.012,dark,kg,kitchenData);
   box(.305,(top+.12)/2,z-bay/2,.61,top-.12,w-bay,baseMat,kg,data('divider'));
   box(.56,(split+clear)/2,mid,.1,split-clear,bay,paint,kg,data('underside-trim'));
   box(.295,split+upper/2,mid,.59,upper,bay,paint,kg,data('upper-case'));
   for(const sign of [-1,1])box(.6,split+upper/2,mid+sign*bay/4,.018,upper-.004,bay/2-.004,paint,kg,data('upper-front'),.002);
  }else{
   const foot=R.plinth/1000;
   box(.295,(top+foot)/2,z,.59,top-foot,w,paint,kg,data('case'));
   box(.27,foot/2,z,.51,foot,w-.002,dark,kg,data('plinth'));
   for(const [lo,hi,key] of [[foot,split,'lower-front'],[split,top,'upper-front']])
    box(.6,(lo+hi)/2,z,.018,hi-lo-.004,w-.004,paint,kg,data(key),.002);
  }
 }
 box(.305,(KR.height+KR.baseTop)/2000,lz+.0095,.61,(KR.height-KR.baseTop)/1000,.019,baseMat,kg,detail('pantry-cheek'));
 const cabinetTop=KR.towerTop/1000,closeY=(KR.towerTop+SOFFIT.bottom)/2000;
 for(const m of UPPERS){
  const x=(m.x+m.w/2)/1000;
  box(x,cabinetTop-m.h/2000,m.d/2000,m.w/1000,m.h/1000,m.d/1000,upMat,kg,detail('upper-case'));
  for(const sign of [-1,1])box(x+sign*m.w/4000,cabinetTop-KR.upperFront/2000,(m.d+10)/1000,m.w/2000-.004,(KR.upperFront-4)/1000,.018,upMat,kg,detail('work-upper-front'));
 }
 const left=(UPPERS[0].x-KR.side)/1000;
 box((left+lx)/2,closeY,.185,lx-left,KR.closure/1000,.37,upMat,kg,detail('work-closure'));
 box((lx+KR.long/1000)/2,closeY,.305,KR.long/1000-lx,KR.closure/1000,.61,baseMat,kg,detail('tower-closure'));
 box(hc,KR.upperBottom/1000-.0125,.195,.894,.025,.31,steel,kg,detail('hood-trim'));
 const ix=(ISLAND.x+ISLAND.width/2)/1000,iz=ISLAND.z/1000,back=ISLAND.backFace/1000;
 box(ix,.06,iz+.295,2.35,.12,.47,dark,kg,detail('island-plinth'));
 box(ix,cy,iz+.02+ISLAND.baseDepth/2000,2.4,KR.body/1000,ISLAND.baseDepth/1000,baseMat,kg,kitchenData);
 for(const m of ISLAND_UNITS)fronts(m,'island',(m.x+m.w/2)/1000,iz+.010);
 box(ix,topY-slab/2,iz+ISLAND.depth/2000,ISLAND.width/1000,slab,ISLAND.depth/1000,topMat,kg,detail('home-island-top'));
 box(ix,cy,iz+back-.0095,ISLAND.backWidth/1000,KR.body/1000,.019,baseMat,kg,detail('home-island-back'));
 for(const sign of [-1,1])for(const [a,b] of [[0,back-.019],[back,ISLAND.endDepth/1000]])
  box(ix+sign*1.2095,cy,iz+(a+b)/2,.019,KR.body/1000,b-a,baseMat,kg,detail('home-island-end'));
 for(const dy of [-.23,0,.23]){
  box(ix-1.221,cy+dy,iz+.295,.005,.06,.165,mat('#fafafa'),kg,detail('home-island-vent'));
  for(let i=-2;i<=2;i++)box(ix-1.224,cy+dy+i*.008,iz+.295,.002,.004,.147,dark,kg,kitchenData);
 }
 for(let i=0;i<4;i++){const x=stoolX(i)/1000,z=stoolZ/1000;cylinder(x,.65,z,.17,.05,oak,kg);cylinder(x,.32,z,.025,.62,ink,kg);cylinder(x,.025,z,.17,.04,ink,kg);}
 }
 for(const [id,p] of buildElectricalPoints({group,box,cylinder,mat,resources,settings}))gardenGroups.set(id,p);
 for(const [id,p] of buildWaterPoints({group,box,cylinder,mat,resources,settings,points:WATER_LAYOUT.points}))gardenGroups.set(id,p);
 if(['building','unit','walk'].includes(mode)&&!wallCutaway)for(const w of CONSTRUCTION_WALLS.filter(w=>w.external)){
  const v=Math.abs(w.a[0]-w.b[0])<.001,h=3.1-HOUSE.height;
  box((w.a[0]+w.b[0])/2,HOUSE.height+h/2,(w.a[1]+w.b[1])/2,v?w.thickness:Math.abs(w.b[0]-w.a[0]),h,v?Math.abs(w.b[1]-w.a[1]):w.thickness,facadeStone,group,{part:'building-apartment-top-band'});
  const centre=[(w.a[0]+w.b[0])/2,(w.a[1]+w.b[1])/2],faces=wallExteriorFaces({margin:.24,centre,normal:v?[1,0]:[0,1],thickness:w.thickness,length:v?Math.abs(w.b[1]-w.a[1]):Math.abs(w.b[0]-w.a[0]),inside:groundBuildingContains,positiveFace:v?0:4,negativeFace:v?1:5}),skin=facadeSkinRows([centre[0],HOUSE.height+h/2,centre[1],v?w.thickness:Math.abs(w.b[0]-w.a[0]),h,v?Math.abs(w.b[1]-w.a[1]):w.thickness],faces,{vertical:v,positiveFace:v?0:4,negativeFace:v?1:5});appendFacadeVeneers(group,skin.skin,facadeStone,resources);beltRows.push(...skin.belt);
 }
 appendFacadeVeneers(group,beltRows,beltMaterial,resources,{part:'garden-storey-separation'});
 const buildingContext=context?buildBuildingContext({group,resources,settings,mode,picks,apartmentOutline:HOUSE_OUTLINE,interactiveDoors:true}):{group:null,floors:new Map()};
 buildSecurityCameras({group,resources,settings,picks});
 buildOwnerCars({group,resources});
 const updateSunlight=daylight?buildDaylight({group,settings,resources,center:BUILDING_CENTER,radius:Math.max(BUILDING_BOUNDS.maxX-BUILDING_BOUNDS.minX,BUILDING_BOUNDS.maxZ-BUILDING_BOUNDS.minZ)*.8,distance:100}):()=>{};
 for(const [id,p] of buildLightingPoints({group,box,cylinder,mat,resources,settings,points:LIGHTING_LAYOUT.points,picks,selectedRoom}))gardenGroups.set(id,p);
 addRoomCornerOcclusion(group,ROOMS.filter(r=>!['garden','outdoor'].includes(r.kind)),resources);
 // One shadow budget for the apartment and common rooms together on mobile.
 group.updateMatrixWorld(true);
 const focusXZ=commonSpace(settings.tourDestination)?commonSpace(settings.tourDestination).walk:(ROOMS.find(r=>r.id===selectedRoom)?.walk||[3,8]),shadowCandidates=[];
 group.traverse(o=>{if(o.isLight&&o.userData.fixtureLight&&o.castShadow)shadowCandidates.push(o);});
 shadowCandidates.sort((a,b)=>{const pa=a.getWorldPosition(new THREE.Vector3()),pb=b.getWorldPosition(new THREE.Vector3());return Math.hypot(pa.x-focusXZ[0],pa.z-focusXZ[1])-Math.hypot(pb.x-focusXZ[0],pb.z-focusXZ[1]);});
 shadowCandidates.slice(6).forEach(light=>{light.castShadow=false;});
 const finishUpgrades=applyArchitecturalMaterials(group);resources.push(...finishUpgrades.values());const updateDaylight=createSceneStateUpdater(group,updateSunlight,settings);updateDaylight(settings);let disposed=false;return {get ready(){return surface.ready();},group,resources,picks,motions,roomGroups,furnitureGroups,doorGroups,shutterGroups,buildingGroups,gardenGroups,buildingContext,wallHeight,updateDaylight,dispose(){if(disposed)return;disposed=true;group.traverse(o=>{if(o.isLight&&o.shadow)o.shadow.dispose();});for(const r of new Set(resources)){r.dispose?.();if(r.isTexture&&r.source)r.source.data=null;}resources.length=picks.length=motions.length=0;for(const map of [roomGroups,furnitureGroups,doorGroups,shutterGroups,buildingGroups,gardenGroups])map.clear();group.removeFromParent();group.clear();}};
}
