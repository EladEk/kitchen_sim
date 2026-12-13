import test from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import {dirname,join} from 'node:path';
import {createTourRenderer} from './tour-renderer.mjs';
import {GRAPHICS_DEFAULT_VERSION,GRAPHICS_DEFAULT_VERSION_KEY,GRAPHICS_PREFERENCE_KEY,graphicsMode,readGraphicsPreference,saveGraphicsPreference} from './graphics-preference.mjs';
import {effectiveGraphicsMode} from './graphics-recovery.mjs';

const root=dirname(fileURLToPath(import.meta.url));
const memory=(seed={})=>{const values=new Map(Object.entries(seed));return {getItem:k=>values.has(k)?values.get(k):null,setItem:(k,v)=>values.set(k,String(v)),removeItem:k=>values.delete(k),_values:values};};
const fake=()=>({dispose(){},forceContextLoss(){},info:{},domElement:{remove(){}}});

test('fresh browsers and invalid values default to the light WebGL2 engine',()=>{
 assert.equal(graphicsMode(undefined),'webgl2');
 assert.equal(graphicsMode('nope'),'webgl2');
 assert.equal(readGraphicsPreference(memory()),'webgl2');
 assert.equal(readGraphicsPreference(null),'webgl2');
 const storage=memory();
 assert.equal(readGraphicsPreference(storage),'webgl2');
 assert.equal(storage.getItem(GRAPHICS_PREFERENCE_KEY),'webgl2');
 assert.equal(storage.getItem(GRAPHICS_DEFAULT_VERSION_KEY),GRAPHICS_DEFAULT_VERSION);
});

test('R163 automatic WebGPU upgrades migrate once to WebGL2 while forced WebGPU is kept',()=>{
 const upgraded=memory({[GRAPHICS_PREFERENCE_KEY]:'auto',[GRAPHICS_DEFAULT_VERSION_KEY]:'163'});
 assert.equal(readGraphicsPreference(upgraded),'webgl2');
 assert.equal(upgraded.getItem(GRAPHICS_PREFERENCE_KEY),'webgl2');
 assert.equal(upgraded.getItem(GRAPHICS_DEFAULT_VERSION_KEY),GRAPHICS_DEFAULT_VERSION);

 const forced=memory({[GRAPHICS_PREFERENCE_KEY]:'webgpu',[GRAPHICS_DEFAULT_VERSION_KEY]:'163'});
 assert.equal(readGraphicsPreference(forced),'webgpu');
 assert.equal(forced.getItem(GRAPHICS_PREFERENCE_KEY),'webgpu');

 const compatible=memory({[GRAPHICS_PREFERENCE_KEY]:'webgl2',[GRAPHICS_DEFAULT_VERSION_KEY]:'163'});
 assert.equal(readGraphicsPreference(compatible),'webgl2');
});

test('manual engine switching persists and still allows WebGPU / auto after the light default',()=>{
 const storage=memory();
 assert.equal(readGraphicsPreference(storage),'webgl2');
 saveGraphicsPreference(storage,'webgpu');
 assert.equal(readGraphicsPreference(storage),'webgpu');
 saveGraphicsPreference(storage,'auto');
 assert.equal(readGraphicsPreference(storage),'auto');
 saveGraphicsPreference(storage,'webgl2');
 assert.equal(readGraphicsPreference(storage),'webgl2');
 assert.equal(effectiveGraphicsMode('webgpu',true),'webgpu');
 assert.equal(effectiveGraphicsMode('auto',true),'webgl2');
 assert.equal(effectiveGraphicsMode('webgl2',true),'webgl2');
});

test('createTourRenderer honours an explicit light or heavy mode without silent swaps',async()=>{
 let gpu=0,gl=0;
 const native={native:true,backend:'webgpu',dispose(){}};
 const options={secure:true,navigator:{gpu:{}},createGL:()=>{gl++;return fake();},loadGPU:async()=>({createWebGPUTourRenderer:async()=>{gpu++;return native;}})};
 const light=await createTourRenderer({...options,mode:'webgl2'});
 assert.equal(light.backend,'webgl2');
 assert.equal(light.reason,'selected');
 assert.equal(gpu,0);
 assert.equal(gl,1);
 light.dispose();
 assert.equal(await createTourRenderer({...options,mode:'webgpu'}),native);
 assert.equal(gpu,1);
 assert.equal(gl,1);
});

test('Hebrew engine picker labels describe WebGL2 as the default and WebGPU as optional/heavy',()=>{
 const source=readFileSync(join(root,'DistrictViewer.jsx'),'utf8');
 assert.match(source,/value="webgl2">WebGL2 · ברירת מחדל קלה</);
 assert.match(source,/value="auto">אוטומטי · WebGPU כשנתמך</);
 assert.match(source,/value="webgpu">כפיית WebGPU · מנוע כבד</);
 assert.match(source,/ברירת המחדל היא WebGL2 הקלה/);
 assert.match(source,/WebGPU \(המנוע הכבד\)/);
 assert(!source.includes('WebGL2 · מצב תאימות ו־VR'));
 assert(!source.includes('כפיית WebGPU · TSL'));
});
