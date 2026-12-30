import {SURVEY} from './kitchen-production.mjs';
const [left,right]=SURVEY.filter(s=>s.id.startsWith('water-'));
export const KITCHEN_SINK_PLUMBING=Object.freeze({
 cabinetId:'sink',position:[(left.x+right.x)/2000,left.y/1000,.055],normal:[0,1],
 spacing:(right.x-left.x)/2000,sourcePage:1,sourceRect:[.613,.539,.033,.032],heightInferred:false
});
