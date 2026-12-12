import test from 'node:test';
import assert from 'node:assert/strict';
import * as THREE from 'three';
import {createFinishNodeMaterial,createFinishAdapter} from './webgpu-finishes.mjs';
import {createRealisticProps} from './realistic-props.mjs';

test('mobile foliage is a Standard cutout without SSS/Physical or relief normals',()=>{
 const map=new THREE.Texture();
 const leaves=new THREE.MeshStandardMaterial({color:'#ffffff',map,alphaTest:.5,roughness:.9});
 leaves.userData={foliage:true,scanKind:'treeImpostor',impostorRevision:185};
 const phone=createFinishNodeMaterial(leaves,{mobile:true});
 assert.equal(phone.type,'MeshStandardNodeMaterial');
 assert(!phone.isMeshPhysicalMaterial);
 assert(phone.opacityNode&&phone.alphaTestNode);
 assert(!phone.thicknessColorNode);
 assert(phone.normalNode);
 assert.equal(phone.userData.tslFinishRevision,180);
 phone.dispose();leaves.dispose();map.dispose();
});

test('desktop foliage keeps SSS while mobile skips cascade self-shadow on cutouts',()=>{
 const map=new THREE.Texture();
 const leaves=new THREE.MeshStandardMaterial({color:'#ffffff',map,alphaTest:.5});
 leaves.userData={foliage:true,scanKind:'treeImpostor',impostorRevision:185};
 const desk=createFinishNodeMaterial(leaves);assert.equal(desk.type,'MeshSSSNodeMaterial');desk.dispose();
 const props=createRealisticProps({trees:[[10,20]],mobile:true});
 try{
  const foliage=props.group.children.filter(o=>/foliage|shrubs/.test(o.name));
  assert(foliage.length);for(const mesh of foliage){assert.equal(mesh.castShadow,false);assert.equal(mesh.receiveShadow,false);}
  const bark=props.group.children.find(o=>/branches/.test(o.name));assert(bark);assert.equal(bark.receiveShadow,true);
 }finally{props.dispose();leaves.dispose();map.dispose();}
});

test('finish adapter clears phone foliage shadows after conversion',()=>{
 const map=new THREE.Texture(),mat=new THREE.MeshStandardMaterial({color:'#ffffff',map,alphaTest:.5});
 mat.userData={foliage:true,scanKind:'treeImpostor',impostorRevision:185};
 const root=new THREE.Group(),mesh=new THREE.InstancedMesh(new THREE.PlaneGeometry(1,2),mat,1);
 mesh.castShadow=mesh.receiveShadow=true;root.add(mesh);
 const adapter=createFinishAdapter({mobile:true});adapter.apply(root);
 assert.equal(mesh.material.type,'MeshStandardNodeMaterial');
 assert.equal(mesh.castShadow,false);assert.equal(mesh.receiveShadow,false);
 adapter.dispose();mat.dispose();map.dispose();mesh.geometry.dispose();
});
