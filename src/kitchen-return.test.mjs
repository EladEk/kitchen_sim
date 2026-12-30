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
 assert.equal(SHORT.reduce((sum,m)=>sum+m.w,0),3336);
 assert.equal(getModule('oven').h,2300);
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

test('finished floor to stone is 902 mm for both counters in both scenes',()=>{
 const detail=createKitchen(DEFAULTS),home=createHomeScene(normalizeHomeSettings({cutaway:false}),{mode:'walk',context:false,daylight:false});
 try{
  for(const [scene,slabs,room] of [[detail,['worktop','island-worktop'],false],[home,['home-sink-worktop','home-island-top'],true]]){
   scene.group.updateMatrixWorld(true);
   const floors=[];
   scene.group.traverse(o=>{if(o.userData.navigationSurface&&(!room||o.userData.roomId==='kitchen'))floors.push(o);});
   assert.equal(floors.length,1);
   const surface=bounds(floors[0]).max.y;
   for(const name of slabs){
    const meshes=parts(scene.group,name);assert.equal(meshes.length,1);
    const bb=bounds(meshes[0]);
    assert.equal(mm(bb.max.y-surface),902,name);
    assert.equal(mm(bb.min.y-surface),890,name);
    assert.equal(mm(bb.max.y-bb.min.y),12,name);
   }
  }
  for(const id of ['drawers-90','hob','island-1','island-2']){
   const unit=detail.moduleGroups.get(id);
   assert.deepEqual(parts(unit,'drawer-front').map(span),[[702,888],[422,698],[122,418]]);
   assert.deepEqual(span(parts(unit,'carcass-side')[0]),[120,890]);
  }
 }finally{detail.dispose();home.dispose();}
});

test('production geometry closes under the measured bulkhead with aligned hob and hood',()=>{
 const s=createKitchen(DEFAULTS);
 try{
  s.group.updateMatrixWorld(true);
  const run=parts(s.group,'hvac-bulkhead').find(o=>o.userData.hvacSection==='work-run');
  assert.deepEqual(bounds(run).min.toArray().map(mm),[1255,2342,-50]);
  assert.deepEqual(bounds(run).max.toArray().map(mm),[5550,2780,605]);
  assert.deepEqual(span(parts(s.group,'upper-closure')[0]),[2300,2342]);
  assert.deepEqual(span(parts(s.group,'tower-closure')[0]),[2300,2342]);
  assert.deepEqual(parts(s.group,'tower-cheek').map(span),[[890,2300],[120,2300]]);
  assert.deepEqual(span(parts(s.group,'pantry-cheek')[0]),[890,2740]);
  const centres=['cooktop-glass','hood-base'].map(k=>mm(bounds(parts(s.group,k)[0]).getCenter(new Vector3()).x));
  assert.deepEqual(centres,[3581,3581]);
  assert.equal(parts(s.group,'hob-vent').length,1);
  assert.equal(parts(s.group,'survey-hood-led').length,1);
  for(const [i,width] of [920,920,900,881].entries()){
   const unit=s.moduleGroups.get('upper-'+i);
   assert.equal(getModule('upper-'+i).w,width);
   assert.deepEqual(parts(unit,'hinged-front').map(span),[[1502,2298],[1502,2298]]);
   assert.deepEqual(span(parts(unit,'carcass-side')[0]),[1512,2300]);
  }
  assert.equal(parts(s.moduleGroups.get('drawers-60'),'drawer-tray').length,3);
  assert.equal(parts(s.moduleGroups.get('drawers-60'),'hinged-front').length,1);
  assert.equal(getModule('mixer').w,450);
  assert.equal(getModule('dishwasher').w,602);
  assert.equal(getModule('sink').w,880);
  assert.deepEqual(changeOpening([],'pullout:inner').openParts,['pullout:front','pullout:inner']);
 }finally{s.dispose();}
});

test('island matches the panel schedule and clears 300 at seats, 290 at ends',()=>{
 const s=createKitchen(DEFAULTS);
 try{
  s.group.updateMatrixWorld(true);
  const part=k=>bounds(parts(s.group,k)[0]),top=part('island-worktop'),back=part('island-back');
  assert.deepEqual(back.getSize(new Vector3()).toArray().map(mm),[2438,770,19]);
  assert.deepEqual(top.getSize(new Vector3()).toArray().map(mm),[2440,12,900]);
  assert.equal(mm(top.max.z-back.max.z),300);
  assert.equal(mm(top.min.x-part('pantry-cheek').max.x),2500);
  assert.equal(mm(top.min.z-ROOM.counterDepth/1000),1100);
  const ends=parts(s.group,'island-end');
  assert.equal(ends.length,2);
  for(const end of ends){
   assert.deepEqual(bounds(end).getSize(new Vector3()).toArray().map(mm),[19,770,610]);
   assert.equal(mm(top.max.z-bounds(end).max.z),290);
  }
  assert.equal(parts(s.group,'island-vent').length,3);
  assert.equal(parts(s.group,'cutlery-divider').length,10);
 }finally{s.dispose();}
});
