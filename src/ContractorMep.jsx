import {FileText,AlertTriangle,ArrowUpRight,Camera} from 'lucide-react';
import {CONTRACTOR_MEP_DISCREPANCIES,CONTRACTOR_MEP_UNREADABLE,CONTRACTOR_MEP_REFERENCES} from './contractor-mep.mjs';
import {ELECTRICAL_LAYOUT,WATER_LAYOUT,LIGHTING_LAYOUT,getRoom} from './home-model.mjs';
import {ProtectedImage} from './DocumentAccess.jsx';

export function ContractorMepFacts({roomId,lang,settings,onChange,onInspect,onSource,compact=false}){
 const he=lang==='he',t=(a,b)=>he?a:b;
 const electrical=ELECTRICAL_LAYOUT.points.filter(p=>p.status==='plan'&&(!roomId||p.roomId===roomId));
 const plumbing=WATER_LAYOUT.points.filter(p=>p.status==='plan'&&(!roomId||p.roomId===roomId));
 const lighting=LIGHTING_LAYOUT.points.filter(p=>p.status==='plan'&&(!roomId||p.roomId===roomId));
 const rows=[...electrical,...plumbing,...lighting];
 const discrepancies=compact?CONTRACTOR_MEP_DISCREPANCIES:CONTRACTOR_MEP_DISCREPANCIES.filter(d=>{
  const plan=rows.find(p=>p.label===d.plan);return !roomId||plan||d.photos.some(()=>false);
 }).filter((d,i,all)=>compact||!roomId||rows.some(p=>p.label===d.plan)||d.photoIds.some(id=>ELECTRICAL_LAYOUT.points.some(p=>p.label===id&&p.roomId===roomId)));
 return <section className={compact?'hs-building-facts hs-electrical-facts':'hs-construction-card hs-electrical-facts'}>
  <h3><FileText size={16}/>{t('תוכניות חשמל ואינסטלציה — דירה 4','Electrical & plumbing plans — apt 4')}</h3>
  <p>{t('נוספו נקודות מגיליונות הקבלן (חשמל/תאורה ואינסטלציה/ניקוז מזגנים). המיקומים מיושרים לקירות תוכנית RG1 ומסומנים כהערכה — אינם מחליפים את סקר הצילומים.','Contractor-sheet points (electrical/lighting and plumbing/AC drainage) were added. Placements are aligned to the RG1 walls and marked as estimates — they do not replace the photo survey.')}</p>
  <label className="hs-electrical-check"><input type="checkbox" checked={settings.showContractorMep!==false} onChange={e=>onChange('showContractorMep',e.target.checked)}/>{t('הצגת נקודות תוכנית הקבלן','Show contractor-plan points')}</label>
  <div className="hs-accuracy-actions">
   <button className="hs-button hs-outline" onClick={()=>onSource('contractor-mep',1)}><FileText size={15}/>{t('תוכנית חשמל ותאורה','Electrical & lighting plan')}</button>
   <button className="hs-button hs-outline" onClick={()=>onSource('contractor-mep',2)}><FileText size={15}/>{t('תוכנית אינסטלציה וניקוז','Plumbing & AC drainage plan')}</button>
  </div>
  <div className="hs-electrical-point-list">{rows.map(p=><button key={p.id} onClick={()=>onInspect(p.id,true)}><bdi>{p.label}</bdi><span>{he?p.he:p.en}<small>{p.drain||p.kind==='stack'||p.kind==='ac-drain'?t('ניקוז / קולטן · תוכנית','Drain / stack · plan'):p.lighting?t('תאורה · תוכנית','Lighting · plan'):t('חשמל · תוכנית','Electrical · plan')}</small></span></button>)}</div>
  {!rows.length&&!compact&&<p className="hs-small-note">{t('אין נקודת תוכנית קבלן בחדר זה.','No contractor-plan point in this room.')}</p>}
  <details className="electrical-video-review" open={compact}><summary><AlertTriangle size={14}/>{t('אי-התאמות מול צילומי הייחוס','Discrepancies vs reference photos')}</summary>
   {discrepancies.map(d=><div key={d.id} data-mep-discrepancy={d.id}><strong>{d.severity}</strong><p>{he?d.he:d.en}</p><small>{d.photos.map(f=>f.split('/').pop()).join(' · ')}</small></div>)}
   {!discrepancies.length&&<p className="hs-small-note">{t('לא סומנה אי-התאמה לחדר זה.','No discrepancy flagged for this room.')}</p>}
  </details>
  {compact&&<details className="electrical-video-review"><summary>{t('תוויות שקשה לקרוא בגיליונות','Hard-to-read plan labels')}</summary>{CONTRACTOR_MEP_UNREADABLE.map((u,i)=><p key={i}>{he?u.he:u.en}</p>)}</details>}
 </section>;
}

export function ContractorPlanPreview({page=1,lang}){
 const he=lang==='he',ref=CONTRACTOR_MEP_REFERENCES.find(r=>r.page===page)||CONTRACTOR_MEP_REFERENCES[0];
 return <figure className="hs-contractor-plan-preview"><ProtectedImage src={ref.image} alt={he?ref.he:ref.en}/><figcaption>{he?ref.he:ref.en}<br/><small>{he?ref.noteHe:ref.noteEn}</small></figcaption></figure>;
}
