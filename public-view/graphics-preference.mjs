export const GRAPHICS_PREFERENCE_KEY='homestudio-graphics-engine';
export const GRAPHICS_DEFAULT_VERSION_KEY='homestudio-graphics-default';
export const GRAPHICS_DEFAULT_VERSION='181';
export const graphicsMode=value=>['auto','webgpu','webgl2'].includes(value)?value:'webgl2';
// R163 preferred automatic WebGPU. Restore the lighter WebGL2 default once;
// explicit WebGPU selections remain respected. Auto/WebGPU stay available in Options.
export function readGraphicsPreference(storage){try{if(storage?.getItem(GRAPHICS_DEFAULT_VERSION_KEY)!==GRAPHICS_DEFAULT_VERSION){const next=storage?.getItem(GRAPHICS_PREFERENCE_KEY)==='webgpu'?'webgpu':'webgl2';saveGraphicsPreference(storage,next);return next;}return graphicsMode(storage?.getItem(GRAPHICS_PREFERENCE_KEY));}catch{return 'webgl2';}}
export function saveGraphicsPreference(storage,value){try{storage?.setItem(GRAPHICS_PREFERENCE_KEY,graphicsMode(value));storage?.setItem(GRAPHICS_DEFAULT_VERSION_KEY,GRAPHICS_DEFAULT_VERSION);}catch{}}
export function graphicsFailureMessage(mode,error){
 if(mode==='webgpu')return error?.code==='WEBGPU_UNAVAILABLE'?'WebGPU כפוי אינו נתמך בדפדפן או במכשיר הזה. בחרו WebGL2 או אוטומטי כדי להמשיך.':'WebGPU כפוי נעצר או לא הצליח להכין את התצוגה. אפשר לנסות שוב או לבחור WebGL2 / אוטומטי.';
 return 'לא ניתן להפעיל את התצוגה במכשיר זה. נסו טעינה מחדש או בחרו מנוע אחר.';
}
