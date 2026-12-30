// Production elevations 27 Dec 2026 (pp. 1–5), wall survey (p. 6).
// All stations are millimetres from the inside corner of the L.
import {TALL_RUN} from './kitchen-return.mjs';
export const SOFFIT=Object.freeze({width:4295,depth:605,bottom:2342});
export const DRAWER_PITCH=Object.freeze([190,280,300]); // top to bottom
const body=DRAWER_PITCH.reduce((a,b)=>a+b),stone=12,baseTop=TALL_RUN.plinth+body;
const worktop=baseTop+stone,upperBottom=worktop+610,towerTop=2180+TALL_RUN.plinth;
export const ROOM=Object.freeze({
 long:5550,short:3336,height:TALL_RUN.ceiling,depth:590,counterDepth:620,
 plinth:TALL_RUN.plinth,body,baseTop,stone,worktop,upperBottom,
 upperHeight:towerTop-upperBottom,upperDepth:350,upperFront:800,towerTop,
 closure:SOFFIT.bottom-towerTop,side:19,sideDepth:610
});
export const OVEN=Object.freeze({drawers:[300,280],bottom:ROOM.plinth+580,height:594,lift:480});
export const WINDOW=Object.freeze({
 x:90,width:940,sill:1029,openingHeight:1640,height:2355-1029,shutterBottom:2355,
 approximate:false,source:'Wall survey, sheet 6',sillInferred:false
});
// Keep the 2500 passage to the 610 mm deep pantry, and the 1100 work aisle.
// Two 19 mm ends and a single 2438 mm rear panel surround 2400 mm of units.
// The owner confirmed both 900 overall and 300 clear beyond the rear face.
// Sheet 4 retains the 610 mm ends. The seating face is recessed 10 mm
// between them, giving 300 clear at the seats and 290 at the end edges.
const baseWidth=2400,width=2440,depth=900,overhang=300,endDepth=610,backFace=depth-overhang;
export const ISLAND=Object.freeze({
 x:ROOM.sideDepth+2500,z:ROOM.counterDepth+1100,width,depth,baseWidth,baseDepth:backFace-ROOM.side-20,backFace,overhang,
 backWidth:baseWidth+2*ROOM.side,backThickness:ROOM.side,endDepth,
 height:worktop,xSource:'Pantry face + 2500',zSource:'Worktop edge + 1100'
});
export const stoolX=i=>ISLAND.x+ISLAND.width/2+(i-1.5)*585;
export const stoolZ=ISLAND.z+ISLAND.depth+260;
// Survey measurements are independent from the photographic overlay. Keep them
// separate from inferred fixture positions and earlier relocation proposals.
export const SURVEY=Object.freeze([
 ['water-a',2075,540],['water-b',2220,540],['drain',2405,0],['sink-power',2410,700],
 ['hood-led',ROOM.long-2000,2200],['socket',3620,615],['three-phase',3820,565],
 ['gas',4205,0],['double',4310,1115],['tower-low',5150,540],['cancelled',5150,1110]
].map(([id,x,y])=>({id,x,y,active:id!=='cancelled'})));
