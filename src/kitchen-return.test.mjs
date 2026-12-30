import test from 'node:test';
import assert from 'node:assert/strict';
import {Box3,Vector3} from 'three';
import {createKitchen} from './scene.js';
import {createHomeScene} from './home-scene.js';
import {HOUSE,normalizeHomeSettings} from './home-model.mjs';
import {SHORT,ROOM,DEFAULTS,getModule} from './model.mjs';
import {TALL_RUN} from './kitchen-return.mjs';
import {changeOpening} from './openings.mjs';

const bounds=o=>new Box3().setFromObject(o,true);
const mm=value=>Math.round(value*1000);
const span=o=>{const b=bounds(o);return [mm(b.min.y),mm(b.max.y)];};
function parts(root,kind){
 const out=[];
 root.traverse(o=>{if(o.userData.part===kind)out.push(o);});
 return out;
}

test('revised tall run fits the original wall and preserves a 102 cm clear bay',()=>{
 assert.equal(ROOM.height,2780);
 assert.equal(TALL_RUN.body+TALL_RUN.plinth,2740);
 assert.equal(TALL_RUN.closure,40);
 assert.equal(TALL_RUN.upperHeight,820);
 assert.equal(TALL_RUN.split,1920);
 assert.equal(TALL_RUN.clearHeight,1901);
 assert.equal(getModule('fridge').bayWidth,1020);
 assert.equal(getModule('pantry').w,600);
 assert.equal(SHORT.reduce((sum,m)=>sum+m.w,0),3300);
 assert.equal(getModule('oven').h,2400);
});

test('the three aligned hinged fronts swing beneath a fixed ceiling closure',()=>{
 const scene=createKitchen(DEFAULTS);
 try{
  scene.group.updateMatrixWorld(true);
  const fridge=scene.moduleGroups.get('fridge'),pantry=scene.moduleGroups.get('pantry');
  for(const cabinet of [fridge,pantry]){
   const caps=parts(cabinet,'ceiling-closure');
   assert.equal(caps.length,1);
   assert.deepEqual(span(caps[0]),[2740,2780]);
   assert.equal(mm(bounds(cabinet).max.y),2780);
  }
  const trim=parts(fridge,'fridge-underside-trim')[0];
  assert.deepEqual(span(trim),[1901,1920]);
  assert.deepEqual(bounds(trim).getSize(new Vector3()).toArray().map(mm),[100,19,1020]);
  const ids=['fridge:upper-door-left','fridge:upper-door-right','pantry:upper-door'];
  for(const active of [[],ids,[]]){
   scene.updateKinematics({openParts:active});
   scene.group.updateMatrixWorld(true);
   for(const id of ids){
    const pivot=scene.openingObjects.get(id)[0];
    const front=parts(pivot,'hinged-front')[0];
    // Both ends of each door retain the standard 2 mm reveal.
    assert.deepEqual(span(front),[1922,2738]);
    assert.equal(Math.abs(pivot.rotation.y)>1,active.includes(id));
   }
   assert.deepEqual(span(parts(fridge,'fridge-door')[0]),[150,1800]);
   assert.deepEqual(span(parts(pantry,'ceiling-closure')[0]),[2740,2780]);
  }
  const state=changeOpening([],'pantry:internal-2');
  const getDrawer=i=>scene.openingObjects.get('pantry:internal-'+i)[0];
  const before=[0,1,2,3].map(i=>bounds(getDrawer(i)).max.x);
  scene.updateKinematics(state);
  scene.group.updateMatrixWorld(true);
  const lower=scene.openingObjects.get('pantry:lower-door')[0];
  assert.equal(Math.abs(lower.rotation.y),Math.PI/2);
  assert.deepEqual(span(parts(lower,'hinged-front')[0]),[122,1918]);
  assert.deepEqual([0,1,2,3].map(i=>mm(bounds(getDrawer(i)).max.x-before[i])),[0,0,300,0]);
  assert.equal(bounds(parts(lower,'hinged-front')[0]).intersectsBox(bounds(getDrawer(2))),false);
 }finally{scene.dispose();}
});

test('apartment walk has the same cabinets and only its kitchen ceiling is raised',()=>{
 const home=createHomeScene(normalizeHomeSettings({cutaway:false}),{mode:'walk',context:false,daylight:false});
 try{
  home.group.updateMatrixWorld(true);
  const ceilings=parts(home.group,'illustrative-ceiling');
  assert(ceilings.some(o=>o.position.y===HOUSE.height));
  assert(ceilings.some(o=>o.userData.roomId==='kitchen'&&mm(o.position.y)===2780));
  for(const id of ['pantry','fridge']){
   const fronts=parts(home.group,id+'-upper-front');
   assert.equal(fronts.length,id==='fridge'?2:1);
   for(const front of fronts)assert.deepEqual(span(front),[1922,2738]);
   assert.deepEqual(span(parts(home.group,id+'-ceiling-closure')[0]),[2740,2780]);
  }
 }finally{home.dispose();}
});
