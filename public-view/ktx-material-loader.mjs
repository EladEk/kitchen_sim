import {fetchLoadingBytes} from '../src/loading-progress.mjs';
import {KTX2Loader} from 'three/addons/loaders/KTX2Loader.js';
import {loadSurfaceTexture} from './surface-detail.mjs';
import {assertWebGPUBasisDimensions} from './compressed-texture-layout.mjs';

// One transcoder/worker pool per renderer. Scans and baked lightmaps used to
// each construct a KTX2Loader, which three.js warns about and which doubles
// Basis worker memory on phones during the long personal-entry startup.
const shared=new WeakMap();
function sharedKtx(renderer){
 let entry=shared.get(renderer);
 if(!entry){
  const ktx=new KTX2Loader().setTranscoderPath('/decoders/basis/').setWorkerLimit(2).detectSupport(renderer);
  entry={ktx,refs:0};
  shared.set(renderer,entry);
 }
 return entry;
}

export function createCompressedMaterialLoader(renderer,fallbacks=new Map()){
 const entry=sharedKtx(renderer);entry.refs++;
 const ktx=entry.ktx;let disposed=false,active=0;
 const pending=new Set();
 const load=async(url,options={})=>{
  if(disposed||options.signal?.aborted)return null;
  // Raster-only scans (e.g. the R180 lawn) skip the Basis transcoder entirely.
  // Alpha impostor atlases on mobile WebGPU also prefer the raster fallback:
  // some Mali ASTC paths drop atlas alpha and draw black silhouette cards.
  if(!/\.ktx2(?:[?#]|$)/i.test(url))return loadSurfaceTexture(url,options);
  const raster=fallbacks.get(url);
  if(options.preferRaster&&raster)return loadSurfaceTexture(raster,options);
  active++;
  try{
   const bytes=await fetchLoadingBytes(url,{signal:options.signal,onProgress:event=>options.onProgress?.(event.fraction*.85)}),buffer=bytes.buffer.slice(bytes.byteOffset,bytes.byteOffset+bytes.byteLength);if(disposed||options.signal?.aborted)return null;
   if(renderer.backend?.isWebGPUBackend)assertWebGPUBasisDimensions(buffer,url);
   const texture=await new Promise((resolve,reject)=>{let done=false;const cancel=()=>{if(done)return;done=true;pending.delete(cancel);reject(new DOMException('Canceled','AbortError'));};pending.add(cancel);ktx.parse(buffer,t=>{if(done||disposed||options.signal?.aborted){t.dispose();if(!done){done=true;pending.delete(cancel);resolve(null);}return;}done=true;pending.delete(cancel);resolve(t);},e=>{if(done)return;done=true;pending.delete(cancel);reject(e);});});
   options.onProgress?.(1);return texture;
  }catch(error){if(disposed||options.signal?.aborted)return null;if(raster){if(error.code==='WEBGPU_TEXTURE_BLOCK_ALIGNMENT')console.warn('THREE.KTX2Loader:',error.message,'Loading the original raster texture.');return loadSurfaceTexture(raster,options);}throw error;}
  finally{active--;if(disposed&&!active&&entry.refs<=0){ktx.dispose();shared.delete(renderer);}}
 };
 return {load,dispose(){if(disposed)return;disposed=true;for(const cancel of [...pending])cancel();pending.clear();entry.refs=Math.max(0,entry.refs-1);if(!active&&entry.refs<=0){ktx.dispose();shared.delete(renderer);}}};
}
