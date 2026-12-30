import React,{useRef} from 'react';
import {SvgElectricalCallouts,selectSvgElectricalPoint} from './ElectricalCallouts.jsx';
import {cabinetSvgStyle,electricalLabelsVisible} from './kitchen-visibility.mjs';
import {KITCHEN_ELECTRICAL_POINTS,KITCHEN_SERVICE_POINTS,KITCHEN_WATER_POINTS,kitchenElectricalElevation} from './kitchen-electrical.mjs';
import {LONG,SHORT,UPPERS,ISLAND,ISLAND_UNITS,ROOM,WINDOW,MATERIALS,STONES} from './model.mjs';
import {TALL_RUN as R} from './kitchen-return.mjs';
import {HOB,HOOD,appliancePlacement} from './appliances.mjs';
import {KITCHEN_SINK as SINK} from './kitchen-sink.mjs';
import {KitchenElectricalPlan,KitchenElectricalElevation} from './KitchenElectrical.jsx';
const C={ink:'#45564c',line:'#9b9f94',faint:'#c8c9be'};
const textStyle={fontFamily:'Arial, sans-serif',fontSize:70,fill:C.ink};
function Dim({x1,y1,x2,y2,label,vertical=false,small=false}){return <g className="svg-dimension"><path d={`M${x1},${y1} L${x2},${y2}`} fill="none" stroke={C.line} strokeWidth="4"/>{[[x1,y1],[x2,y2]].map(([x,y],i)=><path key={i} d={`M${x-22},${y+22}l44,-44`} stroke={C.ink} strokeWidth="5"/>)}<text x={(x1+x2)/2+(vertical?-65:0)} y={(y1+y2)/2+(vertical?0:-35)} textAnchor="middle" transform={vertical?`rotate(-90 ${(x1+x2)/2-65} ${(y1+y2)/2})`:undefined} style={{...textStyle,fontSize:small?55:70}}>{label}</text></g>;}
function Unit({m,x,y,w,h,fill,selected,onSelect,label}){return <g role={onSelect?"button":undefined} tabIndex={onSelect?0:undefined} aria-label={m.name} onClick={()=>onSelect?.(m.id)} onKeyDown={e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();onSelect?.(m.id);}}} className="plan-unit"><rect x={x} y={y} width={w} height={h} fill={selected===m.id?'#9fb5a2':fill} stroke={selected===m.id?'#496a55':'#8b9083'} strokeWidth={selected===m.id?14:5}/>{label&&<text x={x+w/2} y={y+h/2+22} textAnchor="middle" style={{...textStyle,fontSize:Math.min(62,w*.12)}}>{label}</text>}</g>;}
export function FloorPlan({settings,onSelect,onElectricalSelect,zoom=1,calloutBounds={top:8,bottom:8}}){
 const svgRef=useRef(),positions=KITCHEN_SERVICE_POINTS.filter(p=>!p.water||settings.showWater!==false).map(point=>({point,x:point.position[0]*1000,y:point.position[2]*1000}));
 const b=MATERIALS.find(x=>x.id===settings.base)?.color||'#ddd9cf';const stone=STONES.find(x=>x.id===settings.stone)?.color||'#ddd5c2';const h=settings.lang==='he';
 return <div className="electrical-plan-wrap"><svg ref={svgRef} onClickCapture={e=>settings.showElectrical&&selectSvgElectricalPoint(svgRef.current,positions,e,onElectricalSelect)} className="architectural-plan" viewBox="-650 -650 6850 4600" aria-label={h?'תוכנית מטבח בקנה מידה':'Kitchen floor plan to scale'} style={{transform:`scale(${zoom})`}}><defs><pattern id="planGrid" width="100" height="100" patternUnits="userSpaceOnUse"><path d="M100 0H0V100" fill="none" stroke="#d1d1c6" strokeWidth="2" opacity=".38"/></pattern><pattern id="hatch" width="35" height="35" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><line y2="35" stroke="#a6aa9f" strokeWidth="7"/></pattern></defs><rect x="-650" y="-650" width="6850" height="4600" fill="url(#planGrid)"/>
 <path d="M-80,3300 V-80 H5450" fill="none" stroke="#abb0a4" strokeWidth="150"/><path d="M-80,3300 V-80 H5450" fill="none" stroke="url(#hatch)" strokeWidth="140"/>
 <g data-kitchen-window="plan"><rect x={WINDOW.x} y="-155" width={WINDOW.width} height="155" fill="#e2ece4" stroke="#63776c" strokeWidth="6"/><path d={`M${WINDOW.x},-77H${WINDOW.x+WINDOW.width} M${WINDOW.x+WINDOW.width/2},-155V0`} stroke="#63776c" strokeWidth="6"/></g>
 <g className="kitchen-plan-furnishings" style={cabinetSvgStyle(settings)}><path d="M0,0H4850V620H620V1660H0Z" fill={stone} stroke="#6f776b" strokeWidth="7"/>
 {LONG.filter(m=>m.type!=='panel'&&m.type!=='corner').map(m=><Unit key={m.id} m={m} x={m.x+5} y={5} w={m.w-10} h={m.type==='oven'?610:580} fill={m.type==='oven'?b:stone} selected={settings.selected} onSelect={onSelect} label={settings.labels?(h?m.he:m.name.split(' · ')[0]):null}/>)}
 {SHORT.filter(m=>m.type!=='corner').map(m=><Unit key={m.id} m={m} x={5} y={m.z+5} w={['fridge','pantry'].includes(m.type)?660:580} h={m.w-10} fill={['fridge','pantry'].includes(m.type)?b:stone} selected={settings.selected} onSelect={onSelect} label={settings.labels?(h?m.he:m.type==='fridge'?'Fridge':m.type==='pantry'?'Pantry':null):null}/>)}
 <g data-sink-model={SINK.model} role="button" tabIndex="0" aria-label="SCHOCK Vegas 70 Casablanca" onClick={()=>onSelect?.('sink')} onKeyDown={e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();onSelect?.('sink');}}}><rect x={1910-SINK.width/2} y={SINK.centerZ-SINK.depth/2} width={SINK.width} height={SINK.depth} rx="14" fill={SINK.color} stroke="#8e8d7f" strokeWidth="6"/><rect x={1910-SINK.bowl.width/2} y={SINK.centerZ+SINK.bowl.offsetZ-SINK.bowl.depth/2} width={SINK.bowl.width} height={SINK.bowl.depth} rx={SINK.bowl.radius} fill="#d5ccb8" stroke="#aba38f" strokeWidth="7"/><circle cx="1910" cy={SINK.drainZ} r="45" fill="#c1c4bd" stroke="#777f76" strokeWidth="6"/><path d={`M1910 ${SINK.tapZ}V${SINK.tapZ+130}`} stroke="#53695b" strokeWidth="15"/></g>
 <g role="button" tabIndex="0" aria-label="Siemens EX875LYV1E" onClick={()=>onSelect?.('hob')} onKeyDown={e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();onSelect?.('hob');}}}><rect x={appliancePlacement().hobX-HOB.width/2} y={HOB.centerZ-HOB.depth/2} width={HOB.width} height={HOB.depth} rx="10" fill="#29332f" stroke="#a3aaa2" strokeWidth="4"/>{[-235,235].map(dx=><g key={dx}><rect x={3880+dx-115} y="70" width="230" height="400" rx="5" fill="none" stroke="#a4aea4" strokeWidth="3"/><path d={`M${3880+dx-115} 270h230 M${3880+dx-85} 535h170`} stroke="#a4aea4" strokeWidth="3"/></g>)}</g>
 {settings.dimensions&&<g onClick={()=>onSelect?.(HOOD.cabinetId)}><rect x={appliancePlacement().hoodX-HOOD.width/2} y="9" width={HOOD.width} height={HOOD.depth} fill="none" stroke="#6e8d78" strokeWidth="5" strokeDasharray="20 12"/><text x="3920" y="-25" textAnchor="middle" style={{...textStyle,fontSize:40}}>BOXIN LX · 90</text></g>}
 <rect x={ISLAND.x} y={ISLAND.z} width="2440" height="900" rx="7" fill={stone} stroke="#637364" strokeWidth="8"/>
 {ISLAND_UNITS.map(m=><Unit key={m.id} m={m} x={m.x} y={ISLAND.z+20} w={m.w-5} h="590" fill={b} selected={settings.selected} onSelect={onSelect} label={settings.labels?`${m.w}`:null}/>)}
 {[0,1,2,3].map(i=><g key={i}><ellipse cx={ISLAND.x+340+i*585} cy={ISLAND.z+1160} rx="177" ry="155" fill="#b6b5a5" stroke="#687665" strokeWidth="8"/><path d={`M${ISLAND.x+190+i*585},${ISLAND.z+1260}q150,100 300,0`} fill="none" stroke="#687665" strokeWidth="16"/></g>)}
 </g>
 <Dim x1={0} y1={-390} x2={5450} y2={-390} label="5,450 mm"/><Dim x1={-390} y1={0} x2={-390} y2={3300} vertical label="3,300 mm"/>
 <Dim x1={2180} y1={ISLAND.z+1510} x2={4620} y2={ISLAND.z+1510} label="2,440 mm"/><Dim x1={4820} y1={1600} x2={4820} y2={2500} vertical label="900 mm*" small/>
 {settings.dimensions&&<><Dim x1={5030} y1={620} x2={5030} y2={1600} vertical label="≈ 980" small/>{LONG.filter(m=>m.w>30).map(m=><text key={m.id} x={m.x+m.w/2} y="770" textAnchor="middle" style={{...textStyle,fontSize:52}}>{m.w}</text>)}<Dim x1={0} y1={3650} x2={2180} y2={3650} label="≈ 2,180 mm" small/></>}
 <KitchenElectricalPlan settings={settings} onSelect={onElectricalSelect}/>
 <g transform="translate(5400,3050)"><circle r="180" fill="none" stroke="#b1b5a9" strokeWidth="5"/><path d="M0 -125L-38 25L0 4L38 25Z" fill="#667b6a"/><text y="135" textAnchor="middle" style={{...textStyle,fontSize:40}}>PLAN</text></g>
 </svg>{!settings.cleanView&&settings.showElectrical&&electricalLabelsVisible(settings)&&<SvgElectricalCallouts svgRef={svgRef} points={KITCHEN_SERVICE_POINTS.filter(p=>!p.water||settings.showWater!==false)} positions={positions} selectedId={settings.selectedElectricalId} lang={settings.lang} onSelect={onElectricalSelect} zoom={zoom} bounds={calloutBounds}/>}</div>;
}
export function Elevation({settings,onSelect,onElectricalSelect,wall='long',zoom=1,calloutBounds={top:8,bottom:8}}){
 const svgRef=useRef(),positions=[...kitchenElectricalElevation(wall),...KITCHEN_WATER_POINTS.filter(p=>p.wall===wall&&settings.showWater!==false).map(point=>({point,x:point.position[0]*1000,y:ROOM.height-point.height*1000}))];
 const b=MATERIALS.find(x=>x.id===settings.base)?.color,u=MATERIALS.find(x=>x.id===settings.upper)?.color,s=STONES.find(x=>x.id===settings.stone)?.color;const modules=wall==='long'?LONG:SHORT;const width=wall==='long'?5450:3300;
 const xFor=m=>wall==='long'?m.x:3300-m.z-m.w;
 const above=mm=>ROOM.height-mm;
 const tall=(m,x)=>{
  const fridge=m.type==='fridge',bay=fridge?m.bayWidth:m.w,paint=fridge?u:b;
  return <g key={m.id} data-tall-unit={m.id}>
   <rect x={x} y="0" width={m.w} height={R.closure} fill={paint} stroke="#7d8377" strokeWidth="4"/>
   <Unit m={m} x={x} y={above(R.top)} w={bay} h={R.upperHeight} fill={paint} selected={settings.selected} onSelect={onSelect}/>
   {fridge?<><line x1={x+bay/2} x2={x+bay/2} y1={above(R.top)} y2={above(R.split)} stroke="#7d8377" strokeWidth="5"/>
    <rect x={x+bay} y={above(R.top)} width={m.w-bay} height={R.body} fill={b} stroke="#7d8377" strokeWidth="4"/>
    <rect x={x} y={above(R.split)} width={bay} height={R.trim} fill={u} stroke="#7d8377" strokeWidth="3"/>
    <rect x={x+(bay-980)/2} y={above(1800)} width="980" height="1650" fill="#b4b9b0" stroke="#7d8377" strokeWidth="6"/>
    <line x1={x+bay/2} x2={x+bay/2} y1={above(1800)} y2={above(150)} stroke="#657265" strokeWidth="10"/>
    {[3,5,7].map(n=><line key={n} x1={x+50} x2={x+bay-50} y1={above(n*10)} y2={above(n*10)} stroke="#6c7669" strokeWidth="8"/>)}
   </>:<Unit m={m} x={x} y={above(R.split)} w={m.w} h={R.split-R.plinth} fill={b} selected={settings.selected} onSelect={onSelect} label={settings.labels?(settings.lang==='he'?'מזווה':'Pantry'):null}/>}
  </g>;
 };
 const h=settings.lang==='he';
 const fit=appliancePlacement();
 const face=(m,x,y,w,hh,type)=>{const parts=['drawers','hob'].includes(type)?3:type==='sink'?2:1;return <g key={m.id}><Unit m={m} x={x} y={y} w={w} h={hh} fill={b} selected={settings.selected} onSelect={onSelect}/>{Array.from({length:parts-1},(_,i)=>type==='sink'?<line key={i} x1={x+w/2} x2={x+w/2} y1={y} y2={y+hh} stroke="#7d8377" strokeWidth="5"/>:<line key={i} x1={x} x2={x+w} y1={y+hh*(i===0?.25:.625)} y2={y+hh*(i===0?.25:.625)} stroke="#7d8377" strokeWidth="5"/>)}{settings.labels&&<text x={x+w/2} y={y+hh/2} textAnchor="middle" style={{...textStyle,fontSize:50}}>{h?m.he:m.type==='sink'?'Sink':m.type==='hob'?'Cooktop':m.type==='dishwasher'?'Dishwasher':m.type==='oven'?'Oven':m.type==='pantry'?'Pantry':m.type==='fridge'?'Fridge':''}</text>}</g>;};
 return <div className="electrical-plan-wrap"><svg ref={svgRef} onClickCapture={e=>settings.showElectrical&&selectSvgElectricalPoint(svgRef.current,positions,e,onElectricalSelect)} className="architectural-plan elevation" viewBox={`-500 -500 ${width+1000} ${ROOM.height+950}`} style={{transform:`scale(${zoom})`}} aria-label={`${wall} wall elevation to scale`}><path d={`M-150 ${ROOM.height}H${width+150}`} stroke="#7c8678" strokeWidth="12"/><rect x="0" y="0" width={width} height={ROOM.height} fill="#e7e5dc"/>
 <g className="kitchen-elevation-furnishings" style={cabinetSvgStyle(settings)}>
 {modules.filter(m=>['fridge','pantry'].includes(m.type)).map(m=>tall(m,xFor(m)))}
 {/* Fixed elevations on the original 2600 mm sheet are registered to the floor. */}
 <g transform={`translate(0 ${ROOM.height-2600})`}>
 {modules.filter(m=>!['panel','fridge','pantry'].includes(m.type)).map(m=>{const x=xFor(m);return <g key={m.id}>
 {face(m,x,2600-m.h,m.w,m.h-120,m.type)}
 {m.type==='oven'&&<><path d={`M${x} 732h600M${x} 1726h600M${x} 2103h600`} fill="none" stroke="#7d8377" strokeWidth="5"/><rect x={x+18} y="1132" width={m.w-36} height="594" fill="#29332d" stroke="#6c7568" strokeWidth="5"/><rect x={x+45} y="1240" width={m.w-90} height="370" fill="#4c5850"/><rect x={x+65} y="1210" width={m.w-130} height="16" fill="#a4a99e"/></>}
 {m.type==='hob'&&<rect x={x+(m.w-HOB.width)/2} y={2600-fit.hobTop} width={HOB.width} height={HOB.glassHeight} fill="#29332d"/>}
 {m.type==='sink'&&<path d={`M${x+350} 1695V1450q0,-65 65,-65t65,65v25`} fill="none" stroke="#586b5a" strokeWidth="15"/>}
 </g>;})}
 {wall==='long'?<><rect x="0" y="1688" width="4850" height="38" fill={s} stroke="#7d8377" strokeWidth="4"/>{UPPERS.map(m=><g key={m.id}><Unit m={m} x={m.x} y="200" w={m.w} h="900" fill={u} selected={settings.selected} onSelect={onSelect}/>{m.doors===2&&<line x1={m.x+m.w/2} x2={m.x+m.w/2} y1="200" y2="1100" stroke="#7d8377" strokeWidth="5"/>}</g>)}<g onClick={()=>onSelect?.(HOOD.cabinetId)}><rect x={fit.hoodX-HOOD.width/2} y="1100" width={HOOD.width} height={HOOD.trimHeight} fill="#a5ada8" stroke="#64766b" strokeWidth="4"/>{[-300,300].map(dx=><rect key={dx} x={fit.hoodX+dx-17} y="1120" width="34" height="6" fill="#faf2d8"/>)}</g><rect x={fit.hobX-HOB.width/2} y={2600-fit.hobTop} width={HOB.width} height={HOB.glassHeight} fill="#29332d"/><rect x="1090" y={2600-ROOM.height} width="3760" height={ROOM.height-2400} fill="#dedfd5"/></>:<rect x="1640" y="1688" width="1660" height="38" fill={s} stroke="#7d8377" strokeWidth="4"/>}
 </g>
 <rect x="0" y={above(ROOM.plinth)} width={width} height={ROOM.plinth} fill="#a1a6a1"/>
 </g>
 {wall==='long'&&<><g data-kitchen-window="elevation"><rect x={WINDOW.x} y={ROOM.height-WINDOW.sill-WINDOW.height} width={WINDOW.width} height={WINDOW.height} fill="#bfd2c4" stroke="#343d3d" strokeWidth="15"/><line x1={WINDOW.x+WINDOW.width/2} x2={WINDOW.x+WINDOW.width/2} y1={ROOM.height-WINDOW.sill-WINDOW.height} y2={ROOM.height-WINDOW.sill} stroke="#343d3d" strokeWidth="10"/></g></>}
 <Dim x1={0} y1={-240} x2={width} y2={-240} label={`${width.toLocaleString('en-US')} mm`}/><Dim x1={-270} y1={0} x2={-270} y2={ROOM.height} vertical label={`${ROOM.height.toLocaleString('en-US')} mm`}/>
 {modules.filter(m=>m.w>30).map(m=><Dim key={m.id} x1={xFor(m)} y1={ROOM.height+210} x2={xFor(m)+(m.bayWidth||m.w)} y2={ROOM.height+210} label={String(m.bayWidth||m.w)} small/>)}
 <KitchenElectricalElevation settings={settings} wall={wall} onSelect={onElectricalSelect}/>
 {settings.showElectrical&&settings.selectedElectricalId==='electrical-K09'&&wall==='long'&&(()=>{const p=KITCHEN_ELECTRICAL_POINTS.find(p=>p.label==='K09'),a=p.observedPosition,b=p.position;return <g className="electrical-relocation-guide" aria-label={h?'מיקום מקורי והעברה מוצעת של K09':'K09 original and proposed position'}><title>{h?'K09: העברה מוצעת לדופן תא הקלפה; המקור נשאר בצילום':'K09: proposed move to lift-up-compartment side; photo evidence unchanged'}</title><line x1={a[0]*1000} y1={above(a[1]*1000)} x2={b[0]*1000} y2={above(b[1]*1000)} stroke="#aa7638" strokeWidth="13" strokeDasharray="40 22"/><circle data-role="observed-origin" cx={a[0]*1000} cy={above(a[1]*1000)} r="85" fill="#ffffffb0" stroke="#776849" strokeWidth="12" strokeDasharray="25 15"/></g>;})()}
 </svg>{!settings.cleanView&&settings.showElectrical&&electricalLabelsVisible(settings)&&<SvgElectricalCallouts svgRef={svgRef} points={positions.map(p=>p.point)} positions={positions} selectedId={settings.selectedElectricalId} lang={settings.lang} onSelect={onElectricalSelect} zoom={zoom} bounds={calloutBounds}/>}</div>;
}
