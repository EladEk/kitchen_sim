import {createKitchenKinematics} from './kitchen-kinematics.mjs';
import {createSceneStateUpdater} from './scene-state.mjs';
import {createArchitecturalGlass} from './architectural-glass.mjs';
import {DRY_PORCELAIN} from './floor-appearance.mjs';
import {applyArchitecturalMaterials} from './architectural-materials.mjs';
import {instantiateCompleteFurniture} from './complete-furniture.mjs';
import {RectAreaLightUniformsLib} from 'three/addons/lights/RectAreaLightUniformsLib.js';
import {buildLightingPoints} from './home-lighting-scene.js';
import {buildDaylight} from './daylight-scene.js';
import {buildBuildingContext} from './building-scene.js';
import {KITCHEN_ANCHOR} from './home-model.mjs';
import {lightColour} from './lighting-controls.mjs';
import {KITCHEN_LIGHTING_POINTS} from './kitchen-lighting.mjs';
import * as THREE from 'three';
import {INTERIOR_WHITE} from './interior-finish.mjs';
import { RoundedBoxGeometry } from 'three/addons/geometries/RoundedBoxGeometry.js';
import {TALL_RUN as R,hingeTravel} from './kitchen-return.mjs';
import { ROOM,LONG,SHORT,UPPERS,ISLAND,ISLAND_UNITS,WINDOW,MATERIALS,STONES } from './model.mjs';
import {COUNTER} from './model.mjs';
import {DRAWER_PITCH,OVEN,SOFFIT,SURVEY,stoolX,stoolZ} from './kitchen-production.mjs';
import {ORDER} from './specifications.mjs';
import {getOpening,normalizeOpenParts} from './openings.mjs';
import {HOB,HOOD} from './appliances.mjs';
import {createBoxinHood} from './hood.js';
import {createSurfacePalette,metricSurfaceUVs} from './surface-materials.mjs';
import {buildElectricalPoints,buildWaterPoints} from './home-electrical-scene.js';
import {KITCHEN_ELECTRICAL_POINTS,KITCHEN_WATER_POINTS} from './kitchen-electrical.mjs';
import {KITCHEN_SINK_PLUMBING} from './kitchen-plumbing.mjs';
import {SERVICE_COLORS} from './service-colors.mjs';
import {KITCHEN_SINK as SINK} from './kitchen-sink.mjs';
import {createVegasSink,vegasCutoutPath} from './sink.js';
import {createVeredKitchenTap} from './kitchen-tap.js';
import {applyKitchenVisibility,cabinetVisibility,objectVisible,opaqueMesh} from './kitchen-visibility.mjs';
import {createKitchenHvac} from './kitchen-hvac.js';
const M=0.001;
export function createKitchen(settings){
 const group=new THREE.Group(); const picks=[];const resources=[];const moduleGroups=new Map();const openingObjects=new Map();
 const mat=(color,opts={})=>{const m=new THREE.MeshStandardMaterial({color,roughness:.72,...opts});resources.push(m);return m;};
 const b=MATERIALS.find(x=>x.id===settings.base)||MATERIALS[0],u=MATERIALS.find(x=>x.id===settings.upper)||MATERIALS[0],s=STONES.find(x=>x.id===settings.stone)||STONES[0];
 const surface=createSurfacePalette(resources);
 const base=surface(b.wood?'wood':'paint',b.color,{interior:true}),upper=surface(u.wood?'wood':'paint',u.color,{interior:true}),stone=surface(settings.stone==='basalt'?'basalt':'stone',s.color),carcass=surface('paint',ORDER.interiorPreview),interior=surface('paint',ORDER.interiorPreview),plinth=mat('#191b1b',{metalness:.26,roughness:.43}),recess=mat('#716e65'),wall=surface('plaster',INTERIOR_WHITE),metal=mat(settings.hardware==='brass'?'#a58a59':settings.hardware==='steel'?'#a9adab':'#303731',{metalness:.75,roughness:.3}),black=mat('#202522',{roughness:.24,metalness:.25}),glass=mat('#343c3c',{metalness:.4,roughness:.12}),steel=mat('#b5b7b0',{metalness:.75,roughness:.26}),selection=mat('#698878',{transparent:true,opacity:.17,depthWrite:false});
 function box(x,y,z,w,h,d,material,id,parent=group,rounded=false){
  const geo=rounded?new RoundedBoxGeometry(w*M,h*M,d*M,2,Math.min(.004,w*M/10,h*M/10,d*M/4)):new THREE.BoxGeometry(w*M,h*M,d*M);metricSurfaceUVs(geo,[x*M,y*M,z*M]);resources.push(geo);
  const mesh=new THREE.Mesh(geo,material);mesh.position.set(x*M,y*M,z*M);mesh.castShadow=true;mesh.receiveShadow=true;parent.add(mesh);if(id){mesh.userData.id=id;picks.push(mesh);}return mesh;
 }
 function cylinder(x,y,z,r,h,material,parent=group){const geo=new THREE.CylinderGeometry(r*M,r*M,h*M,24);resources.push(geo);const mesh=new THREE.Mesh(geo,material);mesh.position.set(x*M,y*M,z*M);mesh.castShadow=true;parent.add(mesh);return mesh;}
 // A cutaway room, with an actual opening for the narrow window.
 const floorMesh=box(3275,-50,1640,7000,100,3740,surface('porcelain',settings.floor==='harash'?DRY_PORCELAIN.color:settings.floor==='cool'?'#d0d1ca':'#d4cec1',settings.floor==='harash'?{productId:'dry-floor'}:{}));if(settings.floor==='harash'){floorMesh.userData.productId='dry-floor';floorMesh.userData.tile=[1,1];}
 if(settings.floor!=='harash'){
 const tileLine=new THREE.LineBasicMaterial({color:settings.floor==='cool'?'#b8bcb6':'#bcb5a8',transparent:true,opacity:.45});resources.push(tileLine);
 const tileStep=900,tileOrigin=-200;
 for(let x=tileOrigin;x<5700;x+=tileStep){const geo=new THREE.BufferGeometry().setFromPoints([new THREE.Vector3(x*M,.0004,-.2),new THREE.Vector3(x*M,.0004,3.51)]);resources.push(geo);group.add(new THREE.Line(geo,tileLine));}
 for(let z=tileOrigin;z<3600;z+=tileStep){const geo=new THREE.BufferGeometry().setFromPoints([new THREE.Vector3(-.2,.0004,z*M),new THREE.Vector3(5.7,.0004,z*M)]);resources.push(geo);group.add(new THREE.Line(geo,tileLine));}
 }
 floorMesh.userData.navigationSurface=true;
 const visualCeiling=ROOM.height;
 // Keep the orbit view open while the assumed room ceiling blocks overhead
 // sunlight. Transparent glass, rather than the open roof, admits daylight.
 const ceilingMaterial=new THREE.MeshBasicMaterial({colorWrite:false,depthWrite:false,transparent:true,opacity:0});resources.push(ceilingMaterial);
 const solarCeiling=box(ROOM.long/2,visualCeiling+15,ROOM.short/2,ROOM.long,30,ROOM.short,ceilingMaterial);solarCeiling.userData.part='solar-ceiling-occluder';
 box(-75,visualCeiling/2,(ROOM.short-150)/2,150,visualCeiling,ROOM.short+150,wall);
 const hole=WINDOW;
 box(hole.x/2,visualCeiling/2,-75,hole.x,visualCeiling,150,wall);
 box((hole.x+hole.width+ROOM.long)/2,visualCeiling/2,-75,ROOM.long-hole.x-hole.width,visualCeiling,150,wall);
 box(hole.x+hole.width/2,hole.sill/2,-75,hole.width,hole.sill,150,wall);
 box(hole.x+hole.width/2,(hole.sill+hole.openingHeight+visualCeiling)/2,-75,hole.width,visualCeiling-hole.sill-hole.openingHeight,150,wall);
 // Two dark sliding sashes, recessed into the wall with a flush inner face.
 const windowGroup=new THREE.Group();windowGroup.userData.windowId='kitchen-window';group.add(windowGroup);
 const frame=mat('#343d3d',{metalness:.3,roughness:.45}),windowMat=createArchitecturalGlass(resources);
 const windowBox=(x,y,z,w,h,d,material,part)=>{const mesh=box(x,y,z,w,h,d,material,null,windowGroup);if(part==='window-glass')mesh.castShadow=false;mesh.userData={windowId:'kitchen-window',part};return mesh;};
 const boxH=hole.openingHeight-hole.height;
 windowBox(hole.x+hole.width/2,hole.shutterBottom+boxH/2,-69,hole.width,boxH,138,wall,'window-shutter-housing');
 for(let i=0;i<2;i++){
  const x=hole.x+hole.width*(i+.5)/2,z=i?-38:-62,w=hole.width/2,y=hole.sill+hole.height/2;
  for(const zz of [-7,7])windowBox(x,y,z+zz,w-44,hole.height-44,4,windowMat,'window-glass').userData.glazing='double';
  for(const xx of [x-w/2+11,x+w/2-11])windowBox(xx,y,z,22,hole.height-16,24,frame,'window-sash');
  for(const yy of [hole.sill+11,hole.sill+hole.height-11])windowBox(x,yy,z,w,22,24,frame,'window-sash');
  windowBox(x+(i?-1:1)*(w/2-35),y,-15,14,125,16,frame,'window-handle');
 }
 for(const x of [hole.x+15,hole.x+hole.width-15])windowBox(x,hole.sill+hole.height/2,-45,30,hole.height,90,frame,'window-frame');
 for(const y of [hole.sill+15,hole.sill+hole.height-15])windowBox(hole.x+hole.width/2,y,-45,hole.width,30,90,frame,'window-frame');
 windowBox(hole.x+hole.width/2,hole.sill-12,-60,hole.width,24,120,stone,'window-sill');
 const hvacBox=(x,y,z,w,h,d,m,parent,data)=>{const mesh=box(x/M,y/M,z/M,w/M,h/M,d/M,m,null,parent);mesh.userData={...data};return mesh;};
 const hvac=createKitchenHvac({box:hvacBox,mat,surface});group.add(hvac);
 // Survey-only points do not impersonate the older photo callouts. No
 // fixture is created at the cancelled 515 cm high-box station.
 for(const point of SURVEY.filter(p=>['three-phase','hood-led','gas'].includes(p.id))){
  const utility=point.id==='gas'?cylinder(point.x,45,75,14,90,metal):
   box(point.x,point.y,19,point.id==='hood-led'?150:76,76,24,mat('#f4f1ea'),null,group,true);
  utility.userData.part='survey-'+point.id;
  if(point.id==='hood-led')for(const dx of [-33,33]){
   const opening=cylinder(point.x+dx,point.y,32,19,4,mat('#aaa99e'));opening.rotation.x=Math.PI/2;
  }
 }
 const roomStructure=new Set(group.children);
 // Hollow cabinet bodies and independent opening mechanisms reveal the interior.
 const openParts=new Set(normalizeOpenParts(settings.openParts));
 const opened=(id,key)=>openParts.has(`${id}:${key}`);
 function markOpening(object,id,key){
  const openingId=`${id}:${key}`;if(!getOpening(openingId))throw new Error(`Unknown opening ${openingId}`);
  object.userData.openingId=openingId;
  const objects=openingObjects.get(openingId)||[];objects.push(object);openingObjects.set(openingId,objects);
  object.traverse(o=>{if(o.isMesh){o.userData.id=id;o.userData.openingId=openingId;if(!picks.includes(o))picks.push(o);}});
  return object;
 }
 function part(mesh,kind){mesh.userData.part=kind;return mesh;}
 function shell(parent,w,y,h,depth=590,zStart=0,material=interior,openTop=false,finishGroup=null){
  for(const x of [9,w-9]){
   const side=part(box(x,y+h/2,zStart+depth/2,18,h,depth,finishGroup?{upper,base}[finishGroup]:material,null,parent),'carcass-side');
   if(finishGroup)side.userData.finishGroup=finishGroup;
  }
  box(w/2,y+9,zStart+depth/2,w-36,18,depth,material,null,parent);
  if(!openTop)box(w/2,y+h-9,zStart+depth/2,w-36,18,depth,material,null,parent);else for(const zz of [zStart+14,zStart+depth-14])box(w/2,y+h-9,zz,w-36,18,28,material,null,parent);
  box(w/2,y+h/2,zStart+4,w-36,h-36,8,material,null,parent);
 }
 function shelf(parent,w,y,depth=550,zStart=20){part(box(w/2,y,zStart+depth/2,w-38,18,depth,interior,null,parent),'shelf');}
 function tray(parent,w,bottom,height,extension=0,wire=false,index=0,opening=null,depth=490,frontClearance=20){
  const trayGroup=new THREE.Group();trayGroup.userData.part=wire?'wire-basket':'drawer-tray';trayGroup.userData.level=index;parent.add(trayGroup);
  const center=(parent.userData.depth??ROOM.depth)-frontClearance-depth/2+extension,left=40,right=w-40;
  if(wire){
   for(let x=left;x<=right;x+=35)box(x,bottom+5,center,3,3,depth,metal,null,trayGroup);
   for(let z=center-depth/2;z<=center+depth/2;z+=35)box(w/2,bottom+5,z,w-80,3,3,metal,null,trayGroup);
   for(const yy of [bottom+10,bottom+height]){
    for(const x of [left,right])box(x,yy,center,5,5,depth,metal,null,trayGroup);
    for(const zz of [center-depth/2,center+depth/2])box(w/2,yy,zz,w-80,5,5,metal,null,trayGroup);
   }
   for(const x of [left,right])for(const zz of [center-depth/2,center+depth/2])box(x,bottom+height/2,zz,5,height,5,metal,null,trayGroup);
  }else{
   box(w/2,bottom+6,center,w-70,12,depth,mat('#e0e1da'),null,trayGroup);
   for(const x of [left,right])box(x,bottom+height/2,center,12,height,depth,interior,null,trayGroup);
   for(const zz of [center-depth/2,center+depth/2])box(w/2,bottom+height/2,zz,w-70,height,12,interior,null,trayGroup);
  }
  for(const x of [25,w-25]){const rail=box(x,bottom+15,(parent.userData.depth??ROOM.depth)-290+extension/2,8,12,510+extension,steel,null,trayGroup);rail.userData.slideRail=true;}
  if(opening&&opening[0].startsWith('island-')&&opening[1]==='drawer-0'){
   for(const n of [-2,-1,0,1,2])part(box(w/2+142*n,bottom+44,center,6,62,depth-28,interior,null,trayGroup),'cutlery-divider');
  }
  if(opening)markOpening(trayGroup,opening[0],opening[1]);
  return trayGroup;
 }
 function door(parent,w,y,h,side,isOpen,material,id,xOffset=0,key='door'){
  const pivot=new THREE.Group();pivot.position.set((xOffset+(side==='right'?w:0))*M,y*M,((parent.userData.depth??ROOM.depth)+10)*M);pivot.rotation.y=isOpen?(side==='right'?1:-1)*hingeTravel(id+':'+key):0;parent.add(pivot);
  const front=box((side==='right'?-1:1)*w/2,h/2,0,w-4,h-4,18,material,id,pivot,true);part(front,'hinged-front');
  if(id==='fridge'&&key.startsWith('upper-door-'))front.userData.finishGroup='upper';
  {const outline=box((side==='right'?-1:1)*w/2,h/2,11,w-4,h-4,2,selection,null,pivot);outline.userData={activeOpening:`${id}:${key}`,sceneUi:true,part:'opening-selection-outline'};outline.visible=settings.activePart===`${id}:${key}`;outline.castShadow=false;}
  for(const cy of [Math.min(90,h*.18),h-Math.min(90,h*.18)]){
   const hinge=box((side==='right'?-1:1)*20,cy,-14,35,45,12,steel,null,pivot);part(hinge,'soft-close-hinge');
  }
  markOpening(pivot,id,key);return pivot;
 }
 function front(module,parent,w,h,y,type,material,id){
  const z=module.d+10;
  const face=(cx,cy,ww,hh,zz=z,kind='front',key=null)=>{const mesh=part(box(cx,cy,zz,ww-4,hh-4,18,material,id,parent,true),kind);if(key){markOpening(mesh,id,key);{const outline=box(cx,cy,zz+10,ww-4,hh-4,3,selection,null,parent);outline.userData={activeOpening:`${id}:${key}`,sceneUi:true,part:'opening-selection-outline'};outline.visible=settings.activePart===`${id}:${key}`;outline.castShadow=false;markOpening(outline,id,key);}}return mesh;};
  if(['drawers','hob'].includes(type)){
   const heights=DRAWER_PITCH;let top=y+h;
   heights.forEach((hh,i)=>{top-=hh;const key=`drawer-${i}`,dz=opened(id,key)?280:0;tray(parent,w,top+18,hh-(type==='hob'&&i===0?70:48),dz,false,i,[id,key],type==='hob'&&i===1?450:500);face(w/2,top+hh/2,w,hh,z+dz,'drawer-front',key);markOpening(box(w/2,top+hh-15,z+13+dz,w-42,6,6,recess,null,parent),id,key);});
  }else if(type==='sink'){
   door(parent,w/2,y,h,'left',opened(id,'door-left'),material,id,0,'door-left');door(parent,w/2,y,h,'right',opened(id,'door-right'),material,id,w/2,'door-right');
   const pipeMat=mat('#a9aea7',{roughness:.45});
   const drainPoint=SURVEY.find(s=>s.id==='drain');
   const pipePath=new THREE.CatmullRomCurve3([new THREE.Vector3(w*M/2,(ROOM.worktop-SINK.height-5)*M,SINK.drainZ*M),new THREE.Vector3(w*M/2,.59,SINK.drainZ*M),new THREE.Vector3(w*M/2,.49,.20),new THREE.Vector3(w*M/2,.59,.17),new THREE.Vector3((drainPoint.x-module.x)*M,.46,.305),new THREE.Vector3((drainPoint.x-module.x)*M,.12,.305)]);
   const g=new THREE.TubeGeometry(pipePath,24,.023,10,false);resources.push(g);const drain=new THREE.Mesh(g,pipeMat);drain.userData.part='sink-trap';parent.add(drain);
   for(const port of SURVEY.filter(s=>s.id.startsWith('water-'))){const water=box(port.x-module.x,port.y,KITCHEN_SINK_PLUMBING.position[2]/M,12,180,12,mat(settings.showElectrical&&settings.showWater!==false?SERVICE_COLORS.water:'#9aa6a5'),null,parent);part(water,'water-supply');}
   box(w/2,140,310,w-60,14,510,mat('#9b9f96'),null,parent);
  }else if(type==='pullout'){
   const isOpen=opened(id,'front'),dz=isOpen?360:0;
   tray(parent,w,y+30,290,dz,false,0,[id,'front']);tray(parent,w,y+500,130,opened(id,'inner')?300:0,false,1,[id,'inner']);
   const bottles=new THREE.Group();bottles.position.z=dz*M;parent.add(bottles);
   for(const dx of [-90,75]){cylinder(w/2+dx,y+185,320,32,260,mat('#839070'),bottles);cylinder(w/2+dx,y+350,320,11,70,metal,bottles);}
   markOpening(bottles,id,'front');
   face(w/2,y+h/2,w,h,z+dz,'pullout-front','front');markOpening(box(w/2,y+h-16,z+12+dz,w-40,6,6,recess,null,parent),id,'front');
  }else if(type==='pantry'){
   // Four deep pull-outs behind the lower leaf. Their pitch is illustrative.
   const drawerZone=1400,pitch=drawerZone/module.internalDrawers;
   for(let i=0;i<module.internalDrawers;i++){
    const key='internal-'+i;
    tray(parent,w,y+32+i*pitch,pitch-56,opened(id,key)?300:0,false,i,[id,key]);
   }
   shelf(parent,w,y+drawerZone+16);
   shelf(parent,w,R.split);
   upperShelves(parent,w);
   door(parent,w,y,R.split-y,module.hinge,opened(id,'lower-door'),material,id,0,'lower-door');
   door(parent,w,R.split,R.upperHeight,module.hinge,opened(id,'upper-door'),material,id,0,'upper-door');
  }else if(type==='oven'){
   let at=y;
   OVEN.drawers.forEach((hh,i)=>{
    const key='lower-drawer-'+i,dz=opened(id,key)?280:0;
    tray(parent,w,at+18,hh-48,dz,false,i,[id,key],500);
    face(w/2,at+hh/2,w,hh,z+dz,'drawer-front',key);
    markOpening(box(w/2,at+hh-16,z+13+dz,w-42,6,6,recess,null,parent),id,key);
    at+=hh;
   });
   const {bottom,height:ovenH,lift}=OVEN,flapBottom=bottom+ovenH,cap=flapBottom+lift;
   shell(parent,w,bottom,ovenH,570,0,black);
   for(const [i,offset] of [146,336].entries()){
    const rack=new THREE.Group(),yy=bottom+offset;
    rack.userData.part='oven-rack';rack.position.z=opened(id,'oven-rack-'+i)?.26:0;parent.add(rack);
    for(let x=60;x<w-45;x+=40)box(x,yy,330,3,3,450,steel,null,rack);
    for(const zz of [105,555])box(w/2,yy,zz,w-85,5,5,steel,null,rack);
    markOpening(rack,id,'oven-rack-'+i);
   }
   const op=new THREE.Group();op.position.set(0,bottom*M,z*M);op.rotation.x=opened(id,'oven-door')?Math.PI*.46:0;parent.add(op);
   part(box(w/2,(ovenH-78)/2,0,w-8,ovenH-78,26,black,id,op,true),'oven-door');
   box(w/2,235,16,w-76,348,8,glass,id,op);box(w/2,ovenH-120,30,w-120,14,20,metal,null,op,true);
   markOpening(op,id,'oven-door');
   box(w/2,flapBottom-39,z+10,w-8,74,10,steel,null,parent);
   for(const x of [95,w-95]){const dial=cylinder(x,flapBottom-39,z+23,16,15,metal,parent);dial.rotation.x=Math.PI/2;}
   box(w/2,flapBottom-39,z+17,90,22,8,black,null,parent);
   const flapOpen=opened(id,'lift-up');
   face(w/2,flapBottom+lift/2+(flapOpen?lift:0),w,lift,z+(flapOpen?120:0),'lift-up-flap','lift-up');
   for(const x of [35,w-35]){const arm=box(x,flapBottom+210,450,12,310,16,steel,null,parent);arm.rotation.x=flapOpen?-.6:0;part(arm,'HL-lift-arm');markOpening(arm,id,'lift-up');}
   shelf(parent,w,flapBottom+9);shelf(parent,w,cap);shelf(parent,w,(cap+module.h)/2);
   door(parent,w,cap,module.h-cap,'right',opened(id,'top-door'),material,id,0,'top-door');
  }else if(type==='upper'){
   const count=module.doors||1;
   for(let i=0;i<count;i++){const key=count===2?(i?'door-right':'door-left'):'door';door(parent,w/count,y,h,count===2?(i===0?'left':'right'):module.hinge,opened(id,key),material,id,i*w/count,key);}
  }else if(type==='dishwasher'){
   const ap=new THREE.Group();ap.position.set(0,y*M,z*M);ap.rotation.x=opened(id,'door')?Math.PI*.47:0;parent.add(ap);
   part(box(w/2,h/2,0,w-4,h-4,20,material,id,ap,true),'dishwasher-door');box(w/2,h/2,-18,w-45,h-30,10,steel,null,ap);
   markOpening(ap,id,'door');for(let i=0;i<2;i++)tray(parent,w,190+i*360,125,opened(id,`rack-${i}`)?290:0,true,i,[id,`rack-${i}`]);
   box(w/2,h-23,14,180,8,8,metal,null,ap);
  }else if(type==='baskets'){
   door(parent,w,y,h,module.hinge,opened(id,'door'),material,id);
   for(let i=0;i<3;i++)tray(parent,w,y+45+i*230,140,opened(id,`basket-${i}`)?290:0,true,i,[id,`basket-${i}`]);
  }else{
   door(parent,w,y,h,module.hinge||'left',opened(id,'door'),material,id);
   if(module.internalDrawers){
    const levels=module.internalDrawers===3?[[38,150],[232,276],[558,150]]:[[38,285],[394,285]];
    levels.forEach(([dy,hh],i)=>tray(parent,w,y+dy,hh,opened(id,'internal-'+i)?300:0,false,i,[id,'internal-'+i]));
   }
   else if(module.mixerLift){
    const isOpen=opened(id,'mixer-lift');const liftGroup=new THREE.Group();parent.add(liftGroup);const liftY=isOpen?960:450,liftZ=isOpen?850:300;const lift=box(w/2,liftY,liftZ,w-65,22,390,interior,null,liftGroup);part(lift,'mixer-lift-platform');
    for(const x of [35,w-35]){const arm=box(x,(liftY+180)/2,250,12,liftY-180,18,steel,null,liftGroup);part(arm,'mixer-lift-arm');arm.userData.mixerLiftArm=true;}
    const bowl=cylinder(w/2,liftY+85,liftZ+45,85,130,steel,liftGroup);part(bowl,'illustrative-mixer');box(w/2,liftY+180,liftZ-75,100,120,180,mat('#c0c5ba'),null,liftGroup,true);markOpening(liftGroup,id,'mixer-lift');
   }else shelf(parent,w,y+h/2);
  }
 }
 function upperShelves(parent,w){
  for(const fraction of [1/3,2/3])shelf(parent,w,R.split+fraction*R.upperHeight);
 }
 function ceilingClosure(parent,m,finish){
  const cap=part(box(m.w/2,R.top+R.closure/2,R.sideDepth/2,m.w,R.closure,R.sideDepth,
    finish==='upper'?upper:base,m.id,parent),'ceiling-closure');
  cap.userData.finishGroup=finish;
 }
 function cabinet(m){
  if(m.type==='corner'||m.type==='panel')return;
  const p=new THREE.Group();p.userData.cabinetId=m.id;p.userData.depth=m.d;moduleGroups.set(m.id,p);
  if(m.wall==='long')p.position.set(m.x*M,0,0);else if(m.wall==='short'){p.position.set(0,0,(m.z+m.w)*M);p.rotation.y=Math.PI/2;}else {p.position.set((m.x+m.w)*M,0,(ISLAND.z+20+m.d)*M);p.rotation.y=Math.PI;}
  group.add(p);
  if(m.type==='fridge'){
   const white=mat('#dce1d8'),fridgeMetal=mat('#b6b8b1',{metalness:.65,roughness:.4});
   // The 1039 mm station contains a 1020 mm clear bay and its side trim.
   // Centre the appliance in that bay and keep its original 1800 mm height.
   const bay=m.bayWidth,appliance=new THREE.Group();
   appliance.position.x=(bay-m.w)*.5*M;p.add(appliance);
   const liner=new THREE.Group();liner.position.x=30*M;appliance.add(liner);
   shell(liner,m.w-60,150,1650,620,0,white);
   for(let i=0;i<4;i++)box(m.w/2,580+i*300,330,m.w-110,12,530,mat('#b8ccbf',{transparent:true,opacity:.55,roughness:.2}),null,appliance);
   for(let i=0;i<2;i++){const bin=new THREE.Group();bin.position.x=(30+i*(m.w-60)/2)*M;appliance.add(bin);tray(bin,(m.w-60)/2,180,180,opened(m.id,`bin-${i}`)?250:0,false,i,[m.id,`bin-${i}`]);}
   for(let i=0;i<2;i++){
    const w=(m.w-80)/2,side=i?'right':'left',pivot=new THREE.Group();pivot.position.set((i?m.w-40:40)*M,.15,.64);const doorKey=i?'door-right':'door-left';pivot.rotation.y=opened(m.id,doorKey)?(i?1:-1)*Math.PI*.42:0;appliance.add(pivot);
    part(box((i?-1:1)*w/2,825,0,w-5,1650,40,fridgeMetal,m.id,pivot,true),'fridge-door');box((i?-1:1)*(w-15),890,29,9,880,12,metal,null,pivot,true);
    for(let j=0;j<3;j++)box((i?-1:1)*w/2,400+j*360,-52,w-55,65,90,white,null,pivot);markOpening(pivot,m.id,doorKey);
   }
   box(m.w/2,110,635,m.w-65,125,30,plinth,null,appliance);for(let i=0;i<4;i++)box(m.w/2,74+i*20,654,m.w-95,4,5,recess,null,appliance);
   part(box(bay+R.trim/2,(R.plinth+R.clearHeight)/2,R.sideDepth/2,R.trim,
    R.clearHeight-R.plinth,R.sideDepth,base,m.id,p),'fridge-divider');
   const trim=part(box(bay/2,R.split-R.trim/2,R.sideDepth-R.trimDepth/2,bay,R.trim,
    R.trimDepth,upper,m.id,p),'fridge-underside-trim');
   trim.userData.finishGroup='upper';
   shell(p,bay,R.split,R.upperHeight,m.d,0,interior,false,'upper');
   upperShelves(p,bay);
   for(const [i,side] of ['left','right'].entries()){
    const key='upper-door-'+side;
    door(p,bay/2,R.split,R.upperHeight,side,opened(m.id,key),upper,m.id,i*bay/2,key);
   }
   const edge=part(box(bay+(m.w-bay)/2,R.split+R.upperHeight/2,R.sideDepth/2,m.w-bay,
    R.upperHeight,R.sideDepth,upper,m.id,p),'fridge-upper-edge');
   edge.userData.finishGroup='upper';
   ceilingClosure(p,m,'upper');
   return;
  }
  const bodyH=m.type==='pantry'?R.body:m.type==='oven'?ROOM.towerTop-ROOM.plinth:ROOM.body;
  if(m.type==='pantry'){
   shell(p,m.w,R.plinth,bodyH,m.d,0,interior,false,'base');
   ceilingClosure(p,m,'base');
  }else if(m.type==='dishwasher')shell(p,m.w,ROOM.plinth,bodyH,570,0,steel);
  else shell(p,m.w,ROOM.plinth,bodyH,m.d,0,interior,['sink','hob'].includes(m.type));
  if(m.wall!=='island')part(box(m.w/2,60,270,m.w-2,120,510,plinth,null,p),'black-plinth');
  if(m.type==='hob')vent(p,m.w/2,60,527,false);
  front(m,p,m.w,bodyH,120,m.type,base,m.id);
 }
 LONG.forEach(cabinet);SHORT.forEach(cabinet);ISLAND_UNITS.forEach(cabinet);
 // A blind corner has two narrow fixed returns. A full-width leaf here
 // would swing through the mixer cabinet.
 const cornerGroup=new THREE.Group();group.add(cornerGroup);
 const cornerWidth=LONG[0].w,cornerDepth=SHORT.at(-1).w;
 part(box(cornerWidth/2,ROOM.plinth+ROOM.body/2,cornerDepth/2,cornerWidth,ROOM.body,cornerDepth,base,null,cornerGroup),'blind-corner');
 box(cornerWidth/2,60,262.5,cornerWidth,120,525,plinth,null,cornerGroup);
 box(262.5,60,cornerDepth/2,525,120,cornerDepth,plinth,null,cornerGroup);
 // Vent faces have individual horizontal slots. Island grilles sit on its
 // basket end, the hob grille sits in the black kickboard.
 function vent(parent,x,y,z,side){
  const v=new THREE.Group();parent.add(v);v.position.set(x*M,y*M,z*M);v.rotation.y=side?-Math.PI/2:0;
  const kind=side?'island-vent':'hob-vent',width=side?165:215;
  part(box(0,0,0,width,60,5,side?mat('#f7f7f5'):metal,null,v,true),kind);
  for(const dy of [-16,-8,0,8,16])part(box(0,dy,3,width-18,4,2,black,null,v),kind+'-slot');
 }
 const side=ROOM.side,sd=ROOM.sideDepth;
 const tower=moduleGroups.get('oven');
 for(const [x,bottom] of [[-side/2,ROOM.baseTop],[600+side/2,ROOM.plinth]]){
  part(box(x,(ROOM.towerTop+bottom)/2,sd/2,side,ROOM.towerTop-bottom,sd,base,'oven',tower),'tower-cheek');
 }
 // On the return the extended cheek starts above the base, alongside the stone.
 const pantry=moduleGroups.get('pantry');
 part(box(600+side/2,(R.top+ROOM.baseTop)/2,sd/2,side,R.top-ROOM.baseTop,sd,base,'pantry',pantry),'pantry-cheek');
 part(box(600+side/2,R.top+R.closure/2,sd/2,side,R.closure,sd,base,'pantry',pantry),'pantry-cheek-cap');
 // Worktop is a continuous L with a sink cutout, not a sink drawn on solid stone.
 const topH=ROOM.stone;
 const sinkModule=LONG.find(m=>m.id==='sink'),sinkX=sinkModule.x+sinkModule.w/2,sinkZ=SINK.centerZ;
 const topShape=new THREE.Shape();topShape.moveTo(0,0);topShape.lineTo(COUNTER.long-side,0);topShape.lineTo(COUNTER.long-side,ROOM.counterDepth);topShape.lineTo(ROOM.counterDepth,ROOM.counterDepth);topShape.lineTo(ROOM.counterDepth,COUNTER.short-side);topShape.lineTo(0,COUNTER.short-side);topShape.closePath();
 topShape.holes.push(vegasCutoutPath(sinkX,sinkZ));
 const hobX=LONG.find(m=>m.id===HOB.cabinetId).x+450,hobCut=new THREE.Path(),cw=HOB.cutout.previewWidth,cd=HOB.cutout.previewDepth;
 hobCut.moveTo(hobX-cw/2,HOB.centerZ-cd/2);hobCut.lineTo(hobX-cw/2,HOB.centerZ+cd/2);hobCut.lineTo(hobX+cw/2,HOB.centerZ+cd/2);hobCut.lineTo(hobX+cw/2,HOB.centerZ-cd/2);hobCut.closePath();topShape.holes.push(hobCut);
 const topGeo=new THREE.ExtrudeGeometry(topShape,{depth:topH,bevelEnabled:false,curveSegments:12});topGeo.rotateX(Math.PI/2);topGeo.scale(M,M,M);topGeo.translate(0,ROOM.worktop*M,0);const topUV=topGeo.attributes.uv;for(let i=0;i<topUV.count;i++)topUV.setXY(i,topUV.getX(i)/1800,topUV.getY(i)/1800);resources.push(topGeo);const countertop=new THREE.Mesh(topGeo,stone);countertop.castShadow=true;countertop.receiveShadow=true;part(countertop,'worktop');countertop.userData.navigationBoxes=[{min:[0,(ROOM.worktop-topH)*M,0],max:[(COUNTER.long-side)*M,ROOM.worktop*M,ROOM.counterDepth*M]},{min:[0,(ROOM.worktop-topH)*M,ROOM.counterDepth*M],max:[ROOM.counterDepth*M,ROOM.worktop*M,(COUNTER.short-side)*M]}];group.add(countertop);
 const sinkParent=moduleGroups.get('sink'),bowlX=sinkModule.w/2,vegas=createVegasSink(resources);vegas.position.set(bowlX*M,ROOM.worktop*M,sinkZ*M);sinkParent.add(vegas);vegas.traverse(o=>{if(o.isMesh)picks.push(o);});
 const kitchenTap=createVeredKitchenTap(resources);kitchenTap.position.set(bowlX*M,ROOM.worktop*M,SINK.tapZ*M);sinkParent.add(kitchenTap);kitchenTap.traverse(o=>{if(o.isMesh)picks.push(o);});

 // Siemens EX875LYV1E: actual 812 × 520 × 51 mm envelope. Underside details
 // and the selected 780 × 500 mm cutout are a fit illustration, not fabrication data.
 const hobParent=moduleGroups.get(HOB.cabinetId),hobTop=ROOM.worktop+HOB.glassHeight;
 const cooktopGlass=part(box(450,ROOM.worktop+HOB.glassHeight/2,HOB.centerZ,HOB.width,HOB.glassHeight,HOB.depth,black,HOB.cabinetId,hobParent,true),'cooktop-glass');
 cooktopGlass.userData.model=HOB.model;
 part(box(450,ROOM.worktop-(HOB.height-HOB.glassHeight)/2,HOB.centerZ,750,HOB.height-HOB.glassHeight,490,black,HOB.cabinetId,hobParent),'cooktop-body');
 for(const x of [450-HOB.width/2+2,450+HOB.width/2-2])box(x,ROOM.worktop+HOB.glassHeight/2,HOB.centerZ,3,6,HOB.depth,steel,HOB.cabinetId,hobParent);
 const print=mat('#7c847e',{roughness:.6});
 for(const cx of [215,685]){
  // Two linked 400 × 230 mm FlexInduction zones, each with two cooking areas.
  for(const xx of [cx-115,cx+115])box(xx,hobTop+.3,270,1.5,.6,400,print,null,hobParent);
  for(const zz of [70,270,470])box(cx,hobTop+.3,zz,230,.6,1.5,print,null,hobParent);
  for(let i=0;i<12;i++)box(cx-86+i*15,hobTop+.4,535,7,.8,2,print,null,hobParent);
 }
 for(const xx of [410,490])for(const zz of [170,370])box(xx,hobTop+.3,zz,45,.6,1.5,print,null,hobParent);
 // Built-in BOXIN LX in the 900 mm cabinet above the hob. Everything is
 // parented to that cabinet, so inspection reveals the motor and duct as well.
 function hoodCabinet(p,m){
  const start=0,depth=m.d,inner=m.w-36,cy=ROOM.upperBottom+m.h/2;
  for(const x of [9,m.w-9])part(box(x,cy,start+depth/2,18,m.h,depth,interior,null,p),'carcass-side');
  box(m.w/2,cy,start+4,inner,m.h-36,8,interior,null,p);
  const rear=start+depth-HOOD.depth,ductZ=rear+HOOD.ductRearOffset;
  function perforatedShelf(y,kind){
   const shape=new THREE.Shape();shape.moveTo(18,start+8);shape.lineTo(m.w-18,start+8);shape.lineTo(m.w-18,start+depth-8);shape.lineTo(18,start+depth-8);shape.closePath();
   const hole=new THREE.Path();hole.absarc(m.w/2,ductZ,HOOD.shelfHoleDiameter/2,0,Math.PI*2,true);shape.holes.push(hole);
   const geometry=new THREE.ExtrudeGeometry(shape,{depth:18,bevelEnabled:false,curveSegments:40});geometry.rotateX(Math.PI/2);geometry.translate(0,y+9,0);geometry.scale(M,M,M);resources.push(geometry);
   const board=part(new THREE.Mesh(geometry,interior),kind);board.castShadow=board.receiveShadow=true;p.add(board);
  }
  perforatedShelf(ROOM.towerTop-9,'hood-top-panel');perforatedShelf(ROOM.upperBottom+490,'hood-shelf');
  const hood=createBoxinHood({box,cylinder,part,mat,resources,settings,steel,black});
  const bottom=ROOM.upperBottom-HOOD.trimHeight;
  hood.position.set(m.w/2*M,bottom*M,rear*M);p.add(hood);
  // The real collar ends at 361.3 mm; the pipe beyond it is the illustrated
  // installation route and is deliberately outside the product envelope.
  const ductBottom=bottom+HOOD.totalHeight,ductTop=SOFFIT.bottom;
  const ductGeo=new THREE.CylinderGeometry(HOOD.ductDiameter*M/2,HOOD.ductDiameter*M/2,(ductTop-ductBottom)*M,64,1,true);resources.push(ductGeo);
  const duct=part(new THREE.Mesh(ductGeo,mat('#b0b7b2',{metalness:.65,roughness:.42,side:THREE.DoubleSide})),'hood-duct');duct.position.set(m.w/2*M,(ductBottom+ductTop)/2*M,ductZ*M);p.add(duct);
  // Pick targets include the custom punched fascia and diamond filter planes.
  hood.traverse(o=>{if(o.isMesh){o.userData.id=m.id;if(!picks.includes(o))picks.push(o);}});
 }
 // 788 mm carcases with 800 mm fronts, pulled from their lower lip.
 UPPERS.forEach(m=>{
  const p=new THREE.Group();p.userData.cabinetId=m.id;p.userData.depth=m.d;moduleGroups.set(m.id,p);p.position.x=m.x*M;group.add(p);
  if(m.id===HOOD.cabinetId)hoodCabinet(p,m);
  else {
   shell(p,m.w,ROOM.upperBottom,m.h,m.d);
   for(let i=1;i<=m.shelves;i++)shelf(p,m.w,ROOM.upperBottom+i*m.h/3,m.d-30,15);
  }
  front(m,p,m.w,ROOM.upperFront,ROOM.towerTop-ROOM.upperFront,'upper',upper,m.id);
 });
 const first=UPPERS[0].x,last=COUNTER.long-side;
 const endCap=part(box(first-side/2,ROOM.towerTop-400,160,side,800,320,upper),'upper-end-panel');
 endCap.userData.finishGroup='upper';
 const start=first-side;
 const cap=part(box((start+last)/2,ROOM.towerTop+ROOM.closure/2,185,last-start,ROOM.closure,370,upper),'upper-closure');
 cap.userData.finishGroup='upper';
 part(box((last+ROOM.long)/2,ROOM.towerTop+ROOM.closure/2,sd/2,ROOM.long-last,ROOM.closure,sd,base),'tower-closure');
 // The island faces the work aisle. The 2438 mm back is set ten mm
 // inside the end lips, leaving a 300 mm clear overhang at all four seats.
 const mid=ISLAND.x+ISLAND.width/2,iz=ISLAND.z,cy=ROOM.plinth+ROOM.body/2;
 part(box(mid,ROOM.baseTop+ROOM.stone/2,iz+ISLAND.depth/2,ISLAND.width,ROOM.stone,ISLAND.depth,stone,'island-1',group,true),'island-worktop');
 part(box(mid,60,iz+295,ISLAND.baseWidth-50,120,470,plinth),'island-plinth');
 part(box(mid,cy,iz+ISLAND.backFace-side/2,ISLAND.backWidth,ROOM.body,side,base,'island-1'),'island-back');
 for(const sign of [-1,1]){
  const x=mid+sign*(ISLAND.backWidth-side)/2;
  // Split the ends at the rear-panel joint to avoid coplanar faces.
  const end=new THREE.Group();end.userData.part='island-end';group.add(end);
  for(const [a,b] of [[0,ISLAND.backFace-side],[ISLAND.backFace,ISLAND.endDepth]])
   box(x,cy,iz+(a+b)/2,side,ROOM.body,b-a,base,sign<0?'island-0':'island-2',end);
  if(sign<0)for(const dy of [-230,0,230])vent(group,x-side/2-2,cy+dy,iz+295,true);
 }
 for(let i=0;i<4;i++){const model=instantiateCompleteFurniture('barstool',{w:.35,h:.685,d:.35});model.position.set(stoolX(i)*M,0,stoolZ*M);group.add(model);}
 // Subtle countertop objects keep the working surfaces legible.
 const cutting=box(2790,ROOM.worktop+11,280,340,22,260,surface('wood','#b08e60'),null,group,true);cutting.rotation.y=.1;
 cylinder(2690,ROOM.worktop+62,200,52,80,mat('#ddd8c9'));cylinder(2690,ROOM.worktop+106,200,50,9,mat('#a98d65'));
 cylinder(1120,ROOM.worktop+30,260,95,60,mat('#c8c3ae'));for(let i=0;i<4;i++){const geo=new THREE.SphereGeometry(.035,12,8);resources.push(geo);const fruit=new THREE.Mesh(geo,mat(i%2?'#c4aa50':'#74815f'));fruit.position.set(1.08+i*.027,.98,.245+(i%2)*.03);group.add(fruit);}
 const furnishingRoots=group.children.filter(child=>!roomStructure.has(child));
 // Lighting changes are local to this scene group.
 if(!settings.inspection)buildBuildingContext({group,resources,settings,mode:'kitchen',kitchenAnchor:KITCHEN_ANCHOR});
 const updateSunlight=buildDaylight({group,settings,resources,kitchen:true,center:[2.725,0,1.65],radius:45,distance:100});
 {
  const ledmat=mat(lightColour(4000),{emissive:lightColour(4000),emissiveIntensity:2});ledmat.userData.kitchenLed=true;for(const [a,b] of [[first,UPPERS[2].x],[UPPERS[3].x,last]])furnishingRoots.push(box((a+b)/2,ROOM.upperBottom-3,300,b-a,4,12,ledmat));
  RectAreaLightUniformsLib.init();const l=new THREE.RectAreaLight(lightColour(4000),3,3.4,.035);l.userData={fixtureLight:true,part:'kitchen-linear-area-light'};l.position.set(2.95,1.49,.30);l.lookAt(2.95,.92,.55);group.add(l);furnishingRoots.push(l);
 }
 const dimensionGroup=new THREE.Group();group.add(dimensionGroup);dimensionGroup.visible=settings.dimensions;
 const dimmat=new THREE.LineBasicMaterial({color:'#526e60'});resources.push(dimmat);
 function dimension(a,b){const points=[a,b].map(v=>new THREE.Vector3(...v));const g=new THREE.BufferGeometry().setFromPoints(points);resources.push(g);dimensionGroup.add(new THREE.Line(g,dimmat));for(const p of points){const g2=new THREE.BufferGeometry().setFromPoints([p.clone().add(new THREE.Vector3(-.035,.035,.035)),p.clone().add(new THREE.Vector3(.035,-.035,-.035))]);resources.push(g2);dimensionGroup.add(new THREE.Line(g2,dimmat));}}
 dimension([0,2.78,-.15],[ROOM.long*M,2.78,-.15]);dimension([-.15,2.78,0],[-.15,2.78,ROOM.short*M]);
 dimension([ISLAND.x*M,.97,(iz+ISLAND.depth+80)*M],[(ISLAND.x+ISLAND.width)*M,.97,(iz+ISLAND.depth+80)*M]);
 dimension([mid*M,.04,ROOM.counterDepth*M],[mid*M,.04,iz*M]);
 applyKitchenVisibility(furnishingRoots,settings.inspection?'solid':cabinetVisibility(settings),resources);
 if(settings.inspection&&settings.selected&&moduleGroups.has(settings.selected)){const selected=moduleGroups.get(settings.selected);for(const child of group.children)child.visible=child===selected||child.isLight;}
 // Shared observed markers use metre-based helpers; kitchen solids use mm.
 const electricalGroups=new Map(),waterGroups=new Map();
 if(!settings.inspection){
  const tag=(mesh,data)=>{if(data){mesh.userData={...data};picks.push(mesh);}return mesh;};
  const electricalBox=(x,y,z,w,h,d,material,parent,data)=>tag(box(x/M,y/M,z/M,w/M,h/M,d/M,material,null,parent),data);
  const electricalCylinder=(x,y,z,r,h,material,parent,data)=>tag(cylinder(x/M,y/M,z/M,r/M,h/M,material,parent),data);
  for(const [id,p] of buildElectricalPoints({group,box:electricalBox,cylinder:electricalCylinder,mat,resources,settings:{...settings,electricalPresentation:'fixtures'},points:KITCHEN_ELECTRICAL_POINTS}))electricalGroups.set(id,p);
  for(const [id,p] of buildWaterPoints({group,box:electricalBox,cylinder:electricalCylinder,mat,resources,settings:{...settings,electricalPresentation:'fixtures'},points:KITCHEN_WATER_POINTS}))waterGroups.set(id,p);
 }
 const lightingGroups=settings.inspection?new Map():buildLightingPoints({group,box:(x,y,z,w,h,d,m,parent)=>box(x/M,y/M,z/M,w/M,h/M,d/M,m,null,parent),cylinder:(x,y,z,r,h,m,parent)=>cylinder(x/M,y/M,z/M,r/M,h/M,m,parent),mat,resources,settings,points:KITCHEN_LIGHTING_POINTS,picks,interactive:false});
 const finishUpgrades=applyArchitecturalMaterials(group);resources.push(...finishUpgrades.values());const updateDaylight=createSceneStateUpdater(group,updateSunlight,settings);updateDaylight(settings);
 const updateKinematics=createKitchenKinematics(openingObjects,settings);
 const activePicks=[],electricalOccluders=[],allOccluders=[];
 group.traverse(mesh=>{if(mesh.isMesh&&!mesh.userData.electricalId)allOccluders.push(mesh);});
 const refreshInteractionTargets=()=>{activePicks.splice(0,activePicks.length,...picks.filter(objectVisible));electricalOccluders.splice(0,electricalOccluders.length,...allOccluders.filter(m=>objectVisible(m)&&opaqueMesh(m)));};
 refreshInteractionTargets();
 return {group,updateDaylight,updateKinematics,refreshInteractionTargets,lightingGroups,windowGroup,picks:activePicks,moduleGroups,openingObjects,electricalGroups,waterGroups,dimensionGroup,serviceGroups:new Map([...electricalGroups,...waterGroups]),furnishingRoots,roomStructure,electricalOccluders,dispose(){group.traverse(o=>{if(o.isLight&&o.shadow)o.shadow.dispose();});resources.forEach(r=>r.dispose?.());}};
}
