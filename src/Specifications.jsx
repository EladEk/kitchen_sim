import React from 'react';
import {Check,Info,ArrowUpRight,Eye,Box} from 'lucide-react';
import {PRODUCTION_FINISH as finish,SPEC_CONFLICTS,getSpecification} from './specifications.mjs';
import {ALL_CABINETS} from './model.mjs';
import {ApplianceSpecifications} from './ApplianceSpecifications.jsx';
import {SinkSpecification} from './SinkSpecification.jsx';
export function Specifications({lang,selectedId,onSource,onInspect}){
 const he=lang==='he',t=(en,iw)=>he?iw:en;const ids=selectedId?[selectedId]:ALL_CABINETS.map(m=>m.id);
 return <div className="specifications-content"><div className="spec-order-badge"><Check size={15}/>{t('Production plan','תוכנית ייצור')} · {finish.date}</div><p className="spec-intro">{t('Dimensions follow the six production sheets with the revised fridge and pantry elevation.','המידות לפי ששת עמודי תוכנית הייצור ועדכון החזית של המקרר והמזווה.')}</p>
 {(!selectedId||selectedId==='hob'||selectedId==='upper-2')&&<ApplianceSpecifications lang={lang} onSource={onSource}/>}
 {(!selectedId||selectedId==='sink')&&<SinkSpecification lang={lang}/>}
 <div className="ordered-materials">{[[t('Front finish','גוון חזית'),finish.front],[t('Cabinet interior','פנים הארון'),finish.inside],[t('Plinth','צוקל'),t('120 mm · black','120 מ״מ · שחור')],[t('Island back','גב האי'),'2,438 × 770 × 19 mm'],[t('Island ends','דפנות האי'),'610 × 770 × 19 mm']].map(([label,value])=><div key={label}><span>{label}</span><strong dir="ltr">{value}</strong></div>)}</div>
 <p className="material-accuracy-note">{t('Swatch colours, shelf spacing and mechanism travel are illustrative.','הגוונים בתצוגה, המרחקים בין המדפים ומהלך המנגנונים מוצגים להמחשה.')}</p>
 <h3>{selectedId?t('Selected cabinet','הארון הנבחר'):t('Cabinet contents & mechanisms','תכולת הארונות והמנגנונים')}</h3><div className="spec-cabinet-list">{ids.map(id=>{const m=ALL_CABINETS.find(x=>x.id===id),spec=getSpecification(id);if(!m||!spec)return null;return <article key={id} className={spec.status==='conflict'?'has-conflict':''}><div className="spec-cabinet-heading"><Box size={17}/><strong>{he?m.he:m.name}</strong><span className={`spec-status ${spec.status}`}>{spec.status==='confirmed'?t('Specified','מהמפרט'):spec.status==='conflict'?t('Check difference','קיים הבדל'):t('Partly inferred','בחלקו משוער')}</span></div><p>{he?spec.he:spec.en}</p><div className="spec-cabinet-actions"><button onClick={()=>onInspect(id)}><Eye size={14}/>{t('Inspect cabinet in 3D','בדיקת הארון בתלת־ממד')}</button></div></article>;})}</div>
 <h3 className="spec-conflict-heading"><Info size={17}/>{t('Drawing notes','הערות לתוכנית')}</h3><div className="spec-conflict-list">{SPEC_CONFLICTS.map(c=><article key={c.id}><p>{he?c.he:c.en}</p><button className="text-link" onClick={()=>onSource(c.source)}>{t('Earlier order','הזמנה קודמת')}<ArrowUpRight size={13}/></button></article>)}</div>
 </div>;
}
