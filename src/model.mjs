import {TALL_RUN} from './kitchen-return.mjs';
import {solarDefaults} from './solar-lighting.mjs';
import {FINISH_SCHEDULE_VERSION} from './home-finish-schedule.mjs';
import {ROOM,ISLAND,WINDOW} from './kitchen-production.mjs';
export {ROOM,ISLAND,WINDOW};
// Older module IDs remain stable in saved designs even where the width changed.
// At the tower the left cheek starts above the base cabinets. Only the right
// cheek takes floor space. Both runs absorb the remaining width at the blind L.
const chain=(modules,length)=>length-modules.reduce((sum,m)=>sum+m.w,0);
const longBases=[
 { id:'drawers-90', name:'Three drawers', he:'שלוש מגירות', w:1000, type:'drawers' },
 { id:'sink', name:'Sink cabinet · double doors', he:'ארון כיור · שתי דלתות', w:880, type:'sink' },
 { id:'dishwasher', name:'Integrated dishwasher', he:'מדיח אינטגרלי', w:602, type:'dishwasher' },
 { id:'hob', name:'Cooktop · three drawers', he:'כיריים · שלוש מגירות', w:900, type:'hob' },
 { id:'pullout', name:'Bottle pull-out · inner tray', he:'עגלת בקבוקים ונשלף נמוך', w:450, type:'pullout', internalDrawers:2 },
 { id:'storage-57', name:'Door · two deep inner drawers', he:'דלת ושתי מגירות גבוהות', w:450, type:'door', internalDrawers:2, hinge:'right' },
 { id:'oven', name:'Oven tower', he:'מגדל תנור', w:600, type:'oven' },
 { id:'panel', name:'End panel', he:'דופן', w:ROOM.side, type:'panel' }
];
export const LONG=[
 { id:'corner', name:'Blind corner', he:'פינה', w:chain(longBases,ROOM.long), type:'corner' },...longBases
].map((m,i,a)=>({...m,x:chain(a.slice(i),ROOM.long),wall:'long',
 h:['oven','panel'].includes(m.type)?ROOM.towerTop:ROOM.baseTop,d:m.type==='panel'?ROOM.sideDepth:ROOM.depth}));
const shortBases=[
 { id:'fridge', name:'Refrigerator niche', he:'נישת מקרר', w:TALL_RUN.fridgeWidth+TALL_RUN.trim, type:'fridge', bayWidth:TALL_RUN.fridgeWidth },
 { id:'pantry', name:'Full-height pantry · Touch doors', he:'מזווה גבוה · דלתות Touch', w:600, type:'pantry', doors:2, internalDrawers:TALL_RUN.pantryDrawers, hinge:'left' },
 { id:'drawers-60', name:'Single front · three inner drawers', he:'דלת ושלוש מגירות פנימיות', w:600, type:'door', internalDrawers:3, hinge:'left' },
 { id:'mixer', name:'Mixer lift cabinet', he:'מנגנון הרמה למיקסר', w:450, type:'door', hinge:'left', mixerLift:true }
];
export const SHORT=[
 ...shortBases,{ id:'corner-return', name:'Corner return', he:'פינה', w:chain(shortBases,ROOM.short), type:'corner' }
].map((m,i,a)=>({...m,z:chain(a.slice(0,i+1),ROOM.short),wall:'short',h:['fridge','pantry'].includes(m.type)?TALL_RUN.ceiling:ROOM.baseTop,d:ROOM.depth}));
export const COUNTER={long:LONG.find(m=>m.id==='oven').x,short:SHORT.find(m=>m.id==='pantry').z};
export const UPPERS=[920,920,900,881].map((w,i,a)=>({
 id:'upper-'+i,name:'Double upper cabinet',he:'ארון עליון כפול',w,
 x:COUNTER.long-ROOM.side-a.slice(i).reduce((s,n)=>s+n,0),
 wall:'long',type:'upper',h:ROOM.upperHeight,d:ROOM.upperDepth,doors:2,shelves:2
}));
// The working face is viewed from the counter, so its right end is at low x.
export const ISLAND_UNITS=[400,1000,1000].map((w,i,a)=>({id:'island-'+i,
 name:i===0?'Island · three wire baskets':'Island · three drawers',
 he:i===0?'אי · שלוש סלסלות רשת':'אי · שלוש מגירות',w,
 x:ISLAND.x+(ISLAND.width-ISLAND.baseWidth)/2+a.slice(0,i).reduce((n,c)=>n+c,0),
 wall:'island',type:i===0?'baskets':'drawers',h:ROOM.body,d:ISLAND.baseDepth,baskets:i===0?3:0,hinge:'left'}));
export const MATERIALS = [
 { id:'chalk',name:'Chalk',he:'לבן גיר',color:'#e4e1d9' },
 { id:'linen',name:'Linen',he:'פשתן',color:'#c9c2b5' },
 { id:'sand',name:'Soft sand',he:'חול',color:'#b6a58e' },
 { id:'sage',name:'Sage',he:'מרווה',color:'#858e7d' },
 { id:'graphite',name:'Graphite',he:'גרפיט',color:'#424844' },
 { id:'oak',name:'Natural oak',he:'אלון טבעי',color:'#b8956a',wood:true }
];
export const STONES = [
 {id:'taj',name:'Taj Mahal',he:'טאג׳ מהאל',color:'#d5cbb7'},
 {id:'calacatta',name:'Calacatta',he:'קלקטה',color:'#edebe4'},
 {id:'basalt',name:'Basalt',he:'בזלת',color:'#535653'}
];
export const DEFAULTS={finishScheduleVersion:FINISH_SCHEDULE_VERSION,base:'chalk',upper:'chalk',stone:'taj',hardware:'black',floor:'harash',light:'day',solar:solarDefaults(),lampsOn:true,buildingShadows:true,intensity:70,led:true,dimensions:false,labels:false,openParts:[],selected:null,showElectrical:false,showWater:true,showLighting:true,lightControls:{},renderQuality:'realistic',cleanView:false,showElectricalLabels:false,cabinetVisibility:'solid',view:'perspective',lang:'en'};
export const PRESETS={original:{base:'chalk',upper:'chalk',stone:'calacatta',hardware:'black'},oak:{base:'oak',upper:'chalk',stone:'taj',hardware:'brass'},warm:{base:'linen',upper:'chalk',stone:'taj',hardware:'brass'}};
export function getModule(id){ return [...LONG,...SHORT,...UPPERS,...ISLAND_UNITS].find(m=>m.id===id); }
export function clearance(island=ISLAND){return {workAisle:island.z-ROOM.counterDepth,returnAisle:island.x-ROOM.sideDepth};}
export function snapshot(settings){return {schema:1,modelRevision:8,plan:'Anise production 27.12.2026 + revised 2780 mm refrigerator wall + survey + Siemens EX875LYV1E / Elica BOXIN LX 90 sheets + Harash MI402439 floor / VR001221 tap',units:'mm',dimensions:{room:ROOM,island:ISLAND,window:WINDOW,counter:COUNTER,long:LONG,short:SHORT,uppers:UPPERS},settings};}

export const ALL_CABINETS=[...LONG.filter(m=>!['panel','corner'].includes(m.type)),...SHORT.filter(m=>m.type!=='corner'),...UPPERS,...ISLAND_UNITS];
export const OPENABLE_IDS=ALL_CABINETS.map(m=>m.id);
