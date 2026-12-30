/**
 * Tour / district / furniture metadata for the Unreal Android app.
 * Reads the same source modules as the public web viewer — no hand-copied geometry.
 */
import {DISTRICT,DISTRICT_GROUND,PLAN_BOUNDS,districtFootprint} from '../../public-view/district-layout.mjs';
import {FURNITURE_TYPES} from '../../public-view/apartment-editing.mjs';
import {FURNITURE_CATEGORIES} from '../../public-view/furniture-catalog.mjs';
import {BUILDING,BUILDING_FLOORS,BUILDING_CENTER} from '../../src/building-layout.mjs';
import {BUILDING_INTERIORS} from '../../src/building-interiors.mjs';
import {buildingBoxes,destinationStart,parseDestination} from '../../src/building-navigation.mjs';
import {duplexForUnit,duplexOnFloor,duplexStair} from '../../src/building-duplexes.mjs';
import {HOUSE,normalizeHomeSettings} from '../../src/home-model.mjs';
import {ue} from './geometry.mjs';
import * as T from 'three';

const settings=normalizeHomeSettings({
  cutaway:false,furniture:false,openDoors:[],closedBuildingDoors:[],closedShutters:[],
  showWater:false,showElectrical:false,showContractorMep:false,showSecurityCameras:false
});

/** Source (x,z) metres → Unreal plan XY centimetres (same as walkPlan in export.mjs). */
export const boundsOf=b=>[-b.maxZ*100,b.minX*100,-b.minZ*100,b.maxX*100];
const polyBounds=poly=>{
  const xs=poly.map(p=>p[0]),zs=poly.map(p=>p[1]);
  return {minX:Math.min(...xs),maxX:Math.max(...xs),minZ:Math.min(...zs),maxZ:Math.max(...zs)};
};
const rectOf=([a,b])=>boundsOf(polyBounds([a,b]));
const uePoint=([x,z],y=0)=>ue(new T.Vector3(x,y,z));

export function districtMembers(){
  const primary=DISTRICT.find(b=>b.id==='4102');
  return DISTRICT.map(b=>{
    const dx=b.x-(primary?.x||0),dz=b.z-(primary?.z||0);
    return {
      id:b.id,
      x:b.x,z:b.z,
      angle:b.angle||0,
      mirror:!!b.mirror,
      primary:b.id==='4102',
      // Offset of this plot from 4102 in Unreal centimetres (shell instances).
      offset:ue(new T.Vector3(dx,0,dz)).map(n=>Object.is(n,-0)?0:+n.toFixed(4)),
      yaw:+((b.angle-(primary?.angle||0))*180/Math.PI).toFixed(4),
      footprint:(()=>{const f=districtFootprint(b,0);return boundsOf(f);})()
    };
  });
}

export function furnitureCatalog(){
  const kinds=Object.entries(FURNITURE_TYPES).map(([id,spec])=>({
    id,
    he:spec.he,
    // centimetres for Unreal placement
    size:[spec.size[0],spec.size[1],spec.size[2]],
    base:spec.base||0,
    minDepth:spec.minDepth??20,
    category:FURNITURE_CATEGORIES.find(c=>c.kinds.includes(id))?.id||'decor'
  }));
  return {
    format:'KitchenSimFurnitureCatalog',
    version:1,
    categories:FURNITURE_CATEGORIES.map(c=>({id:c.id,he:c.he,kinds:[...c.kinds]})),
    kinds
  };
}

function floorUnits(level){
  const floor=BUILDING_FLOORS[level];
  // Keep every floor slot. Duplex 32 occupies floors 5 and 6; destinationStart
  // already routes the upper slot to the entry-floor landing.
  return floor.units.map(u=>{
    const dest=`unit:${u.number}:${level}`;
    const start=destinationStart(dest,settings,[]);
    const poly=u.polygon;
    const duplex=duplexForUnit(u.number,level);
    return {
      number:u.number,
      destination:dest,
      duplex:!!duplex,
      duplexUpper:!!duplex&&level===duplex.upperFloor,
      eye:uePoint(start.position,HOUSE.eyeHeight+start.floor*BUILDING.storey),
      look:uePoint([
        start.position[0]-Math.sin(start.yaw)*2,
        start.position[1]-Math.cos(start.yaw)*2
      ],HOUSE.eyeHeight*.82+start.floor*BUILDING.storey),
      bounds:boundsOf(polyBounds(poly)),
      polygon:poly.map(([x,z])=>[-z*100,x*100])
    };
  });
}

function floorLifts(level){
  const source=BUILDING_INTERIORS.floors[level];
  return (source.lifts||[]).map(lift=>{
    const [x,z]=lift.doorCenter;
    const landing=destinationStart(`floor:${level}`,settings,[]);
    return {
      id:String(lift.id),
      door:uePoint([x,z],level*BUILDING.storey),
      // Stand just outside the door, facing in.
      eye:uePoint([x+1.05,z],HOUSE.eyeHeight+level*BUILDING.storey),
      look:uePoint([x,z],HOUSE.eyeHeight*.85+level*BUILDING.storey),
      callRadius:205 // cm
    };
  });
}

function floorBlocks(level){
  const source=BUILDING_INTERIORS.floors[level];
  const closed=normalizeHomeSettings({
    ...settings,
    closedBuildingDoors:(source.doors||[]).map(d=>d.id)
  });
  const openBoxes=buildingBoxes(level,settings,[]);
  const doorBoxes=buildingBoxes(level,closed,[]).filter(b=>b.buildingDoorId);
  const pack=(b,action)=>({
    bounds:boundsOf(b),
    action,
    minY:(b.minY??level*BUILDING.storey)*100,
    maxY:(b.maxY??(level+1)*BUILDING.storey)*100
  });
  // Open-leaf boxes stay solid. Closed-leaf boxes drop out of the walk while
  // the matching door action is open, matching public-view collision.
  return [
    ...openBoxes.map(b=>pack(b, b.liftDoor?`lift:${b.liftDoor}`:'')),
    ...doorBoxes.map(b=>pack(b, `door:${b.buildingDoorId}`))
  ];
}

function floorDomains(level){
  const floor=BUILDING_FLOORS[level];
  const polys=level===0
    ?[...(floor.gardens||[]).map(g=>g.plot),...floor.envelope.map(p=>p.polygon),floor.core].filter(Boolean)
    :[...floor.envelope.map(p=>p.polygon),...(floor.balconies||[])];
  return polys.filter(p=>p?.length>=3).map(p=>boundsOf(polyBounds(p)));
}

export function tourManifest(){
  const floors=[];
  for(let level=0;level<BUILDING.levels;level++){
    const he=level?`קומה ${level}`:'קומת קרקע';
    const stair=BUILDING_INTERIORS.floors[level].stairs;
    const duplex=duplexOnFloor(level),privateStair=duplexStair(duplex);
    floors.push({
      level,
      he,
      elevation:Math.round(level*BUILDING.storey*100),
      units:floorUnits(level),
      lifts:floorLifts(level),
      blocks:floorBlocks(level),
      domains:floorDomains(level),
      stair:stair?{rect:rectOf(stair.rect),source:stair.rect}:null,
      duplex:privateStair?{
        unit:duplex.unit,
        entryFloor:duplex.entryFloor,
        upperFloor:duplex.upperFloor,
        longFlight:rectOf(privateStair.longFlightRect),
        shortFlight:rectOf(privateStair.shortFlightRect),
        cornerLanding:rectOf(privateStair.cornerLandingRect),
        source:{
          longFlight:privateStair.longFlightRect,
          shortFlight:privateStair.shortFlightRect,
          cornerLanding:privateStair.cornerLandingRect
        }
      }:null
    });
  }
  const destinations=[];
  for(const floor of floors){
    destinations.push({
      id:`floor:${floor.level}`,
      he:floor.he,
      floor:floor.level,
      unit:null,
      eye:floor.lifts[0]?.eye||uePoint(BUILDING_CENTER,HOUSE.eyeHeight+floor.level*BUILDING.storey),
      look:floor.lifts[0]?.look||uePoint(BUILDING_CENTER,floor.level*BUILDING.storey)
    });
    for(const unit of floor.units){
      destinations.push({
        id:unit.destination,
        he:`דירה ${unit.number}`,
        floor:floor.level,
        unit:unit.number,
        eye:unit.eye,
        look:unit.look
      });
    }
  }
  return {
    building:BUILDING.number,
    storey:Math.round(BUILDING.storey*100),
    eyeHeight:Math.round(HOUSE.eyeHeight*100),
    radius:Math.round(HOUSE.playerRadius*100),
    levels:BUILDING.levels,
    ground:{
      west:DISTRICT_GROUND.west,east:DISTRICT_GROUND.east,
      north:DISTRICT_GROUND.north,south:DISTRICT_GROUND.south
    },
    district:districtMembers(),
    floors,
    destinations,
    unitSlots:floors.reduce((n,f)=>n+f.units.length,0),
    uniqueUnits:new Set(floors.flatMap(f=>f.units.map(u=>u.number))).size,
    defaultDestination:'unit:4:0'
  };
}

export function tourViews(tour){
  const [x,y,z]=BUILDING_CENTER;
  const orbit=[
    ['חזית',37,15,42],['פינה',-38,12,38],['עורף',-38,16,-37],
    ['צד',37,13,-40],['גג',0,55,4],['מתחם',90,40,70]
  ].map(([name,dx,dy,dz])=>({
    name,eye:ue(new T.Vector3(x+dx,y+dy,z+dz)),look:ue(new T.Vector3(x,y*.4,z))
  }));
  // First walk destination becomes an optional eye-level start after overview.
  const start=tour.destinations.find(d=>d.id===tour.defaultDestination);
  if(start)orbit.push({name:'כניסה לדירה 4',eye:start.eye,look:start.look,walk:true,destination:start.id});
  return orbit;
}

export {parseDestination,settings as tourSettings};
