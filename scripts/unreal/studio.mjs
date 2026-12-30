/**
 * Personal-studio metadata for the Unreal app, read from the same modules as
 * Home Studio / Kitchen Studio. Positions are Unreal centimetres.
 */
import {ROOMS,HOME_FINISHES,FLOOR_FINISHES,ELECTRICAL_LAYOUT,WATER_LAYOUT,LIGHTING_LAYOUT,
  GARDEN_LAYOUT,SERVICE_YARD,EXTERIOR_LAYOUT,PLOT,HOUSE_OUTLINE,WALLS,yardItem,FURNITURE} from '../../src/home-model.mjs';
import {YARD_LIMITS} from '../../src/yard-design.mjs';
import {CAMERA_SPEC,CAMERA_DEFAULTS} from '../../src/security-camera-settings.mjs';
import {cameraTargets} from '../../src/security-cameras.mjs';
import {KITCHEN_ELECTRICAL_POINTS,KITCHEN_WATER_POINTS} from '../../src/kitchen-electrical.mjs';
import {ROOM,ISLAND,WINDOW,LONG,SHORT,UPPERS,ISLAND_UNITS} from '../../src/model.mjs';
import {solarDefaults} from '../../src/solar-lighting.mjs';
import {extractFloorMap} from '../../public-view/floor-map-geometry.mjs';
import {BUILDING} from '../../src/building-layout.mjs';
import {ue} from './geometry.mjs';
import * as T from 'three';

const hex=c=>/^#/.test(c||'')?c:'#ffffff';
const rgb=c=>{const n=parseInt(hex(c).slice(1),16);return [((n>>16)&255)/255,((n>>8)&255)/255,(n&255)/255].map(x=>+x.toFixed(4));};
const pos=p=>ue(new T.Vector3(p[0],p[1]??0,p[2]??0));
const poly=pts=>pts.map(([x,z])=>[-z*100,x*100]);

function service(point,layer){
  return {
    id:point.id,
    label:point.label||point.id,
    kind:point.kind||layer,
    layer,
    room:point.roomId||'',
    mep:point.status==='plan'||point.source==='contractor-mep',
    position:pos(point.position||[0,0,0])
  };
}

const boundsOf=b=>[-b.maxZ*100,b.minX*100,-b.minZ*100,b.maxX*100];
const boundsFromPoly=p=>{
  const xs=p.map(v=>v[0]),zs=p.map(v=>v[1]);
  return boundsOf({minX:Math.min(...xs),maxX:Math.max(...xs),minZ:Math.min(...zs),maxZ:Math.max(...zs)});
};
const kitchen=FURNITURE.find(f=>f.id==='outdoor-kitchen');
const kitchenBox=kitchen?(()=>{
  const swap=Math.abs(Math.sin(kitchen.rotation||0))>.5;
  const w=swap?kitchen.d:kitchen.w,d=swap?kitchen.w:kitchen.d;
  return boundsOf({
    minX:kitchen.position[0]-w/2,maxX:kitchen.position[0]+w/2,
    minZ:kitchen.position[1]-d/2,maxZ:kitchen.position[1]+d/2
  });
})():null;

export function studioManifest(){
  const shed=yardItem('shed',{}),pergola=yardItem('pergola',{}),fence=yardItem('fence',{});
  return {
    format:'KitchenSimStudio',
    version:2,
    solar:solarDefaults(),
    rooms:ROOMS.map(r=>({id:r.id,he:r.he,polygon:poly(r.polygon||[])})),
    wallFinishes:HOME_FINISHES.map(f=>({id:f.id,he:f.he,colour:rgb(f.color)})),
    floorFinishes:FLOOR_FINISHES.map(f=>({id:f.id,he:f.he,colour:rgb(f.color)})),
    overlays:[
      ...ELECTRICAL_LAYOUT.points.map(p=>service(p,'electrical')),
      ...WATER_LAYOUT.points.map(p=>service(p,'water')),
      ...LIGHTING_LAYOUT.points.map(p=>service(p,'lighting')),
      ...KITCHEN_ELECTRICAL_POINTS.map(p=>service({...p,roomId:'kitchen'},'kitchen-electrical')),
      ...KITCHEN_WATER_POINTS.map(p=>service({...p,roomId:'kitchen'},'kitchen-water'))
    ],
    yard:{
      limits:YARD_LIMITS,
      defaults:{shed,pergola,fence},
      shedWall:SERVICE_YARD.shed.wall,
      shedDoorWidth:SERVICE_YARD.shed.door.width,
      gardenBounds:boundsOf(GARDEN_LAYOUT.bounds),
      plot:poly(PLOT),
      house:poly(HOUSE_OUTLINE),
      chamber:boundsFromPoly(SERVICE_YARD.manhole.access),
      safeWindow:boundsOf(SERVICE_YARD.safeWindow),
      porch:boundsOf(EXTERIOR_LAYOUT.porch),
      court:boundsOf(EXTERIOR_LAYOUT.court),
      ac:EXTERIOR_LAYOUT.units.map(u=>({body:boundsOf(u.body),front:boundsOf(u.front)})),
      outdoorKitchen:kitchenBox,
      fenceRuns:GARDEN_LAYOUT.fence.runs.map(run=>({
        id:run.id,he:run.he,a:[-run.a[1]*100,run.a[0]*100],b:[-run.b[1]*100,run.b[0]*100]
      })),
      fenceCurb:GARDEN_LAYOUT.fence.curb
    },
    cameras:{
      spec:CAMERA_SPEC,
      defaults:CAMERA_DEFAULTS.map(c=>({...c,colour:rgb(c.color),normalUe:[-c.normal[1],c.normal[0]]})),
      walls:WALLS.filter(w=>CAMERA_DEFAULTS.some(c=>c.wall===w.id)).map(w=>({
        id:w.id,a:[-w.a[1]*100,w.a[0]*100],b:[-w.b[1]*100,w.b[0]*100],thickness:w.thickness*100
      })),
      targets:cameraTargets({}).map(t=>({id:t.id,label:t.label,point:pos(t.point)}))
    },
    kitchenSheet:{
      room:ROOM,island:ISLAND,window:WINDOW,
      long:LONG.map(m=>({id:m.id,he:m.he,x:m.x,w:m.w,h:m.h,d:m.d,type:m.type})),
      short:SHORT.map(m=>({id:m.id,he:m.he,z:m.z,w:m.w,h:m.h,d:m.d,type:m.type})),
      uppers:UPPERS.map(m=>({id:m.id,he:m.he,x:m.x,w:m.w,h:m.h,d:m.d})),
      islandUnits:ISLAND_UNITS.map(m=>({id:m.id,he:m.he||m.id,x:m.x,w:m.w}))
    }
  };
}

export function floorMaps(group){
  const maps=[];
  for(let level=0;level<BUILDING.levels;level++){
    const extracted=extractFloorMap(group,{elevation:level*BUILDING.storey});
    maps.push({
      level,
      walls:extracted.walls.map(poly),
      doors:extracted.doors.map(d=>({
        id:d.id,
        kind:d.kind,
        defaultOpen:!!d.defaultOpen,
        closed:poly(d.closed),
        open:poly(d.open)
      })),
      furniture:extracted.furniture.map(item=>({kind:item.kind,polygon:poly(item.polygon)}))
    });
  }
  return maps;
}

export function collectDoorBindings(group){
  const doors=[];
  group.traverse(o=>{
    const d=o.userData?.tourDoor;
    if(d)doors.push({id:'door:'+d.id,object:o,door:d});
  });
  return doors;
}
