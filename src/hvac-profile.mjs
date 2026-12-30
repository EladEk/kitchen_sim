import {SOFFIT,ROOM} from './kitchen-production.mjs';
// Kitchen-local metres, x from the narrow window toward the hall. The entry
// projection follows the plan's return (303.64) and hall jamb (889.47).
// Grilles remain photographic estimates. The work run follows survey sheet 6.
const scale=50*25.4/72/1000;
export const HVAC_PROFILE=Object.freeze({
 bottom:SOFFIT.bottom/1000,top:ROOM.height/1000,back:-.05,
 sections:[
  {id:'work-run',start:(ROOM.long-SOFFIT.width)/1000,end:ROOM.long/1000,front:SOFFIT.depth/1000},
  {id:'hall-entry',start:ROOM.long/1000,end:(1260.78-889.47)*scale,front:(357.52-303.64)*scale}
 ],
 grilles:[
  {id:'work-supply',section:'work-run',x:2.65,y:2.585,width:.5,height:.17},
  {id:'hall-large',section:'hall-entry',x:6.045,y:2.585,width:1.0,height:.23}
 ],
 controller:{x:5.18,y:2.575,width:.14,height:.125},
 photoPage:11,sourceFile:'277903.jpg',dimensionsInferred:true
});
