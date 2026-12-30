/**
 * Personal-studio metadata for the Unreal app, read from the same modules as
 * Home Studio / Kitchen Studio. Positions are Unreal centimetres.
 */
import {ROOMS,HOME_FINISHES,FLOOR_FINISHES,ELECTRICAL_LAYOUT,WATER_LAYOUT,LIGHTING_LAYOUT} from '../../src/home-model.mjs';
import {KITCHEN_ELECTRICAL_POINTS,KITCHEN_WATER_POINTS} from '../../src/kitchen-electrical.mjs';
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

export function studioManifest(){
  return {
    format:'KitchenSimStudio',
    version:1,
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
    ]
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
