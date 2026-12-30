// Owner's revised refrigerator-wall elevation, millimetres. The top closure
// fills the remaining space above the cabinets. It is not a moving door.
const ceiling=2780, plinth=120, body=2620, upperHeight=820;
const top=plinth+body, split=top-upperHeight, trim=19;
export const TALL_RUN=Object.freeze({
 ceiling,plinth,body,top,closure:ceiling-top,upperHeight,split,
 fridgeWidth:1020,trim,trimDepth:100,clearHeight:split-trim,
 sideDepth:610,pantryDrawers:4
});

// The lower pantry leaf clears its internal drawers when perpendicular to the case.
export const hingeTravel=(id,isFridge=false)=>['pantry:lower-door','drawers-60:door','storage-57:door','island-0:door','mixer:door'].includes(id)?Math.PI/2:Math.PI*(isFridge?.42:.43);
