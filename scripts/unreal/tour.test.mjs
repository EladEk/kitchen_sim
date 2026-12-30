import test from 'node:test';
import assert from 'node:assert/strict';
import {tourManifest,furnitureCatalog,tourViews,districtMembers} from './tour.mjs';
import {DISTRICT} from '../../public-view/district-layout.mjs';
import {FURNITURE_TYPES} from '../../public-view/apartment-editing.mjs';

test('district members match the public eight-building layout',()=>{
  const members=districtMembers();
  assert.deepEqual(members.map(m=>m.id),DISTRICT.map(b=>b.id));
  assert.equal(members.filter(m=>m.primary).length,1);
  assert.equal(members.find(m=>m.primary).id,'4102');
  for (const m of members) {
    assert.equal(m.offset.length,3);
    assert.equal(m.footprint.length,4);
    assert(m.footprint[0]<=m.footprint[2]&&m.footprint[1]<=m.footprint[3]);
  }
  assert.deepEqual(members.find(m=>m.primary).offset,[0,0,0]);
});

test('tour manifest covers nine floors, units, lifts and walk blocks',()=>{
  const tour=tourManifest();
  assert.equal(tour.building,4102);
  assert.equal(tour.levels,9);
  assert.equal(tour.floors.length,9);
  assert.equal(tour.district.length,8);
  assert.equal(tour.defaultDestination,'unit:4:0');
  const unitCount=tour.floors.reduce((n,f)=>n+f.units.length,0);
  assert.equal(unitCount,43);
  assert.ok(tour.destinations.some(d=>d.id==='unit:4:0'));
  assert.ok(tour.destinations.some(d=>d.id==='floor:8'));
  for (const floor of tour.floors) {
    assert.ok(floor.blocks.length>50,`floor ${floor.level} blocks`);
    assert.ok(floor.domains.length>=1);
    assert.equal(floor.lifts.length,2);
    assert.equal(floor.elevation,floor.level*tour.storey);
  }
  const duplex=tour.floors.flatMap(f=>f.units).filter(u=>u.duplex);
  assert.ok(duplex.some(u=>u.number===32));
});

test('furniture catalog mirrors the web editor kinds and categories',()=>{
  const catalog=furnitureCatalog();
  assert.equal(catalog.format,'KitchenSimFurnitureCatalog');
  assert.equal(catalog.kinds.length,Object.keys(FURNITURE_TYPES).length);
  assert.equal(catalog.categories.length,8);
  assert.ok(catalog.kinds.every(k=>k.he&&k.size.length===3&&k.category));
});

test('tour views include orbit cameras and a walkable apartment start',()=>{
  const tour=tourManifest();
  const views=tourViews(tour);
  assert.ok(views.length>=6);
  assert.ok(views.some(v=>v.walk&&v.destination==='unit:4:0'));
  assert.ok(views.every(v=>v.eye.length===3&&v.look.length===3));
});
