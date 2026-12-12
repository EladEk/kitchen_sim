import test from 'node:test';
import assert from 'node:assert/strict';
import * as THREE from 'three';
import {readFileSync} from 'node:fs';
import {mergeDistrictParts} from './district.mjs';
import {ensureLightMapUVs,createFinishNodeMaterial} from './webgpu-finishes.mjs';
import {photorealQuality} from './photoreal-quality.mjs';
import {createAdaptiveQuality,mobilePixelRatio} from './adaptive-quality.mjs';

test('district merges retain uv1 for lightmapped apartment geometry',()=>{
 const g=new THREE.BoxGeometry(1,1,1).toNonIndexed(),n=g.attributes.position.count;
 g.setAttribute('uv1',new THREE.Float32BufferAttribute(new Float32Array(n*2).fill(.35),2));
 const merged=mergeDistrictParts([{geometry:g,matrix:new THREE.Matrix4().makeTranslation(2,0,0)}]);
 assert(merged.attributes.uv1,'uv1 must survive the district batch');
 assert.ok(Math.abs(merged.attributes.uv1.getX(0)-.35)<1e-6);
 merged.dispose();g.dispose();
});

test('ensureLightMapUVs invents uv1 from uv when a lightMap is present',()=>{
 const root=new THREE.Group(),g=new THREE.PlaneGeometry(1,1),m=new THREE.MeshStandardMaterial();
 m.lightMap=new THREE.Texture();const mesh=new THREE.Mesh(g,m);root.add(mesh);
 assert(!g.attributes.uv1);ensureLightMapUVs(root);assert(g.attributes.uv1);
 assert.equal(g.attributes.uv1.count,g.attributes.uv.count);
 m.lightMap.dispose();m.dispose();g.dispose();
});

test('mobile WebGPU foliage is a physical cutout, not SSS; lawn keeps a photoscan path',()=>{
 const map=new THREE.Texture();map.userData.scanTechnique='photoscan';
 const leaves=new THREE.MeshStandardMaterial({color:'#ffffff',map,alphaTest:.5});leaves.userData={foliage:true};
 const phone=createFinishNodeMaterial(leaves,{mobile:true});
 assert.equal(phone.type,'MeshPhysicalNodeMaterial');assert(phone.opacityNode);assert(phone.alphaTestNode);
 const grass=new THREE.MeshStandardMaterial({color:'#ffffff',map});grass.userData={siteSurface:'grass'};
 const lawn=createFinishNodeMaterial(grass,{mobile:true});assert(lawn.colorNode);assert.equal(lawn.type,'MeshPhysicalNodeMaterial');
 phone.dispose();lawn.dispose();leaves.dispose();grass.dispose();map.dispose();
});

test('phone quality budget raises DPR above 1x and uses one shadow cascade from tier 1',()=>{
 assert.equal(mobilePixelRatio({mobile:true,lowEnd:true,pixelRatio:3.25}),1.25);
 const auto=createAdaptiveQuality({mobile:true,lowEnd:true,pixelRatio:3.25,mode:'auto'}).profile;
 assert.equal(auto.tier,1);assert(auto.ratio>=1.05);assert.equal(auto.effects,false);
 assert.equal(photorealQuality({mobile:true,tier:1}).cascades,1);
 assert.equal(photorealQuality({mobile:true,tier:0}).cascades,2);
 assert.equal(photorealQuality({mobile:false,tier:0}).cascades,3);
});

test('scans and lightmaps share one KTX2 loader; atlas color prefers raster on phones',()=>{
 const loader=readFileSync(new URL('./ktx-material-loader.mjs',import.meta.url),'utf8');
 assert.match(loader,/WeakMap/);assert.match(loader,/preferRaster/);
 const scans=readFileSync(new URL('./scanned-materials.mjs',import.meta.url),'utf8');
 assert.match(scans,/load:compressed\?\.load/);
 const core=readFileSync(new URL('./scanned-material-core.mjs',import.meta.url),'utf8');
 assert.match(core,/preferRaster:!!\(mobile&&p\.atlas&&channel==='color'\)/);
 const viewer=readFileSync(new URL('./DistrictViewer.jsx',import.meta.url),'utf8');
 assert.match(viewer,/createBakedLightmaps\(\{renderer,signal:loadAbort\.signal,loader:scans\.load\}\)/);
});
