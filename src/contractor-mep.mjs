// Contractor MEP sheets for Apartment 4 / building 4102.
// Phone photos of the drawings — placements are room-aligned estimates on the
// RG1 wall network, not measured sheet takeoffs. Photo inventory stays
// authoritative for observed faceplates; plan points fill missing MEP detail.
import {SERVICE_COLORS} from './service-colors.mjs';

export const CONTRACTOR_MEP_COLORS=Object.freeze({
 drain:SERVICE_COLORS.water,
 stack:'#1a5f8f',
 acDrain:'#3d9bcc'
});

export const CONTRACTOR_MEP_REFERENCES=[
 {
  page:1,
  id:'contractor-electrical',
  file:'electrical-lighting-apt4.jpg',
  he:'תוכנית חשמל ותאורה — דירה 4',
  en:'Electrical & lighting plan — apartment 4',
  image:'/house/contractor-plans/electrical-lighting-apt4.jpg',
  noteHe:'צילום טלפון של גיליון הקבלן. סימוני מעגלים קטנים וחלק מתוויות המקרא מטושטשים.',
  noteEn:'Phone photo of the contractor sheet. Small circuit marks and some legend labels are blurry.'
 },
 {
  page:2,
  id:'contractor-plumbing',
  file:'plumbing-ac-drainage-apt4.jpg',
  he:'תוכנית אינסטלציה וניקוז מזגנים — דירה 4',
  en:'Plumbing & AC drainage plan — apartment 4',
  image:'/house/contractor-plans/plumbing-ac-drainage-apt4.jpg',
  noteHe:'צילום טלפון. תוואי ø40 כחול מציין ניקוז מזגנים; קולטנים וצמג/צנג מסומנים בנפרד.',
  noteEn:'Phone photo. Blue ø40 runs mark AC drainage; stacks and rain/AC shafts are labelled separately.'
 }
];

export const CONTRACTOR_MEP_SOURCE={
 id:'contractor-mep',
 kind:'gallery',
 he:'תוכניות חשמל ואינסטלציה — דירה 4',
 en:'Electrical & plumbing plans — apartment 4',
 pages:CONTRACTOR_MEP_REFERENCES.map(r=>r.page),
 references:CONTRACTOR_MEP_REFERENCES
};

// Plan-only electrical points that are not already covered by the photo survey.
// along = PDF points on the host wall (same convention as home-electrical.mjs).
const pe=(label,roomId,kind,wallId,along,side,height,he,en,extra={})=>({
 id:`electrical-${label}`,label,roomId,kind,wallId,along,side,height,he,en,
 evidence:[],status:'plan',source:'contractor-mep',page:1,planSheet:'electrical',
 positionInferred:true,dimensionsInferred:true,...extra
});

export const CONTRACTOR_ELECTRICAL_POINTS=[
 pe('P-PANEL','living','preparation','entry-east',130,-1,1.55,'לוח חשמל ראשי ליד הכניסה','Main electrical panel beside entrance',{width:.28,boxHeight:.42,planSymbol:'panel'}),
 pe('P-ENTRY-INTERCOM','living','intercom','entry-east',120,-1,1.4,'הכנת אינטרקום / עינית בכניסה לפי התוכנית','Entrance intercom / peephole prep per plan',{boxHeight:.18,width:.09,planSymbol:'intercom-entry',photoConflict:'M01'}),
 pe('P-AC-LIV','living','preparation','bed-a-north',820,-1,2.2,'הכנה למזגן בסלון (h≈220)','Living-room AC power prep (h≈220)',{planSymbol:'ac-power',photoMatch:'H02'}),
 pe('P-TV-LIV','living','preparation','bed-a-north',745,-1,.4,'הכנת TV בקיר המדיה בסלון','Living media-wall TV prep',{planSymbol:'tv',width:.11}),
 pe('P-DATA-LIV','living','preparation','bed-a-north',732,-1,.4,'הכנת תקשורת / נתונים בקיר המדיה','Living media-wall data / telecom prep',{planSymbol:'data',width:.11}),
 pe('P-OUT-LIV-N','living','outlet','north',900,1,.4,'שקע נמוך בקיר הצפוני של הסלון','Low socket on living north wall'),
 pe('P-OUT-LIV-W','living','outlet','patio-west',280,1,.4,'שקע נמוך ליד הוויטרינה — צד פנים','Low socket beside slider — interior side'),
 pe('P-SW-PATIO-A','living','control','patio-west',270,1,1.1,'מפסק נוסף ליד הוויטרינה (בנק 8)','Additional slider switch bank point (circuit 8)',{planNote:'plan shows four switch modules; photo survey has L04/L05 only'}),
 pe('P-SW-PATIO-B','living','control','patio-west',292,1,1.1,'מפסק נוסף שני ליד הוויטרינה','Second additional slider switch',{planNote:'plan shows four switch modules; photo survey has L04/L05 only'}),
 pe('P-DW','kitchen','outlet','wet-north',1105,-1,.4,'שקע ייעודי למדיח כלים','Dedicated dishwasher outlet',{planSymbol:'appliance'}),
 pe('P-OVEN','kitchen','outlet','wet-north',1000,-1,.4,'שקע ייעודי לתנור','Dedicated oven outlet',{planSymbol:'appliance'}),
 pe('P-FRIDGE','kitchen','outlet','kitchen-east',185,-1,1.7,'שקע מקרר לפי התוכנית (h≈170)','Fridge outlet per plan (h≈170)',{planSymbol:'appliance',photoConflict:'K01'}),
 pe('P-BED-A-DATA','bedroom-a','preparation','bed-a-south',700,-1,.75,'הכנת נתונים באזור שולחן העבודה — חדר 1','Desk-area data prep — bedroom 1',{planSymbol:'data'}),
 pe('P-BED-A-DESK','bedroom-a','outlet','bed-a-south',720,-1,.75,'שקע נוסף באשכול שולחן העבודה — חדר 1','Extra desk-cluster outlet — bedroom 1'),
 pe('P-BED-B-DATA','bedroom-b','preparation','bed-b-south',700,-1,.75,'הכנת נתונים באזור שולחן העבודה — חדר 2','Desk-area data prep — bedroom 2',{planSymbol:'data'}),
 pe('P-BED-B-DESK','bedroom-b','outlet','bed-b-south',720,-1,.75,'שקע נוסף באשכול שולחן העבודה — חדר 2','Extra desk-cluster outlet — bedroom 2'),
 pe('P-M-SW-L','master','control','west',760,1,.6,'מפסק ליד המיטה — צד חלון (h=60)','Bedside switch — window side (h=60)',{planSymbol:'bedside'}),
 pe('P-M-SW-R','master','control','west',860,1,.6,'מפסק ליד המיטה — צד פנימי (h=60)','Bedside switch — inner side (h=60)',{planSymbol:'bedside'}),
 pe('P-M-TV','master','preparation','ensuite-east',708,1,1.1,'הכנת TV מול המיטה בחדר ההורים','Master TV prep opposite the bed',{planSymbol:'tv',photoMatch:'M05'}),
 pe('P-M-DATA','master','preparation','ensuite-east',695,1,1.1,'הכנת נתונים מול המיטה','Master data prep opposite the bed',{planSymbol:'data'}),
 pe('P-M-AC','master','preparation','bed-b-south',750,1,2.2,'הכנה למזגן בחדר ההורים','Master bedroom AC power prep',{planSymbol:'ac-power'}),
 pe('P-C-AC','bedroom-c','preparation','bed-c-north',900,-1,2.2,'הכנה למזגן בחדר העבודה','Home-office AC power prep',{planSymbol:'ac-power'}),
 pe('P-B-AC','bedroom-b','preparation','bed-b-south',650,-1,2.2,'הכנה למזגן בחדר 2','Bedroom 2 AC power prep',{planSymbol:'ac-power'}),
 pe('P-A-AC','bedroom-a','preparation','bed-a-south',650,-1,2.2,'הכנה למזגן בחדר 1','Bedroom 1 AC power prep',{planSymbol:'ac-power'}),
 pe('P-S-AC','safe-room','preparation','safe-west',600,1,2.2,'הכנה למזגן / מערכת סינון בממ״ד','Safe-room AC / filtration power prep',{planSymbol:'ac-power',photoMatch:'S06'}),
 pe('P-BATH-OUT','bathroom','outlet','bath-west',480,1,1.1,'שקע מוגן ליד כיור הרחצה','Protected outlet by bathroom vanity'),
 pe('P-BATH-HEAT','bathroom','outlet','bath-west',490,1,2.2,'שקע גבוה למחמם מגבות / גוף חימום','High outlet for towel heater / heater',{planSymbol:'appliance'}),
 pe('P-ENSUITE-OUT','ensuite','outlet','ensuite-east',700,-1,1.1,'שקע מוגן ליד כיור רחצת ההורים','Protected outlet by en-suite vanity'),
 pe('P-LAUNDRY-W','laundry','outlet','utility-east',380,-1,1.6,'שקע כביסה לפי התוכנית (h≈160)','Washer outlet per plan (h≈160)',{photoConflict:'U01'}),
 pe('P-LAUNDRY-D','laundry','outlet','utility-east',445,-1,1.6,'שקע מייבש לפי התוכנית (h≈160)','Dryer outlet per plan (h≈160)',{photoConflict:'U02'}),
 pe('P-BOILER','hall','control','bath-west',470,-1,1.4,'מפסק דוד / אינדיקציה במסדרון','Hall boiler switch / indicator',{planSymbol:'boiler'}),
 pe('P-HALL-OUT','hall','outlet','master-east',720,1,.4,'שקע נמוך במסדרון','Low hall outlet')
];

// Plan lighting that is missing or only simulated in the photo inventory.
const plCeiling=(label,roomId,pdf,he,en,extra={})=>({
 id:`lighting-${label}`,label,roomId,pdf,mount:'ceiling',height:2.75,drop:.18,he,en,
 evidence:[],status:'plan',source:'contractor-mep',page:1,planSheet:'electrical',
 positionInferred:true,dimensionsInferred:true,...extra
});
const plWall=(label,roomId,wallId,along,side,he,en,extra={})=>({
 id:`lighting-${label}`,label,roomId,wallId,along,side,mount:'wall',height:2.2,he,en,
 evidence:[],status:'plan',source:'contractor-mep',page:1,planSheet:'electrical',
 positionInferred:true,dimensionsInferred:true,...extra
});

export const CONTRACTOR_LIGHTING_POINTS=[
 plCeiling('P-DIN','living',[980,250],'גוף תלייה מעל פינת האוכל לפי התוכנית','Dining pendant per plan',{drop:.45,planCircuit:'1a'}),
 plWall('P-LIV-WALL','living','patio-west',280,1,'גוף קיר בסלון ליד הוויטרינה','Living wall light beside the slider',{planCircuit:'2b'}),
 plWall('P-M-WALL','master','west',760,1,'גוף קיר בחדר ההורים','Master bedroom wall light',{height:1.4,planCircuit:'8c'}),
 plCeiling('P-CLOSET','master',[780,700],'תאורת ארון / פינת לבוש בחדר ההורים','Master closet / dressing light'),
 plWall('P-BATH-MIRROR','bathroom','bath-west',480,1,'תאורת מראה בחדר הרחצה','Bathroom mirror light',{height:1.9}),
 plWall('P-ENSUITE-MIRROR','ensuite','ensuite-south',650,-1,'תאורת מראה ברחצת ההורים','En-suite mirror light',{height:1.9}),
 plCeiling('P-HALL-1','hall',[860,480],'תאורת מסדרון לפי התוכנית','Hall light per plan',{replacesSimulation:'SIM-H'}),
 plCeiling('P-BATH-C','bathroom',[1010,425],'תאורת תקרה בחדר הרחצה לפי התוכנית','Bathroom ceiling light per plan',{replacesSimulation:'SIM-BATH'}),
 plCeiling('P-UTIL','laundry',[1120,405],'תאורת אזור השירות לפי התוכנית','Utility light per plan',{replacesSimulation:'SIM-UTILITY'}),
 plCeiling('P-WC','powder',[851,365],'תאורת שירותי אורחים לפי התוכנית','Guest WC light per plan',{replacesSimulation:'SIM-WC'}),
 plCeiling('P-ENSUITE-C','ensuite',[661,686],'תאורת תקרה ברחצת ההורים לפי התוכנית','En-suite ceiling light per plan',{replacesSimulation:'SIM-ENSUITE'}),
 plCeiling('P-BED-A','bedroom-a',[715,381],'תאורת תקרה בחדר 1 לפי התוכנית','Bedroom 1 ceiling light per plan',{replacesSimulation:'SIM-B1'})
];

// Plumbing / drainage / AC condensate from the second sheet.
const pw=(label,roomId,kind,wallId,along,side,height,he,en,extra={})=>({
 id:`water-${label}`,label,roomId,kind,wallId,along,side,height,he,en,
 evidence:[],status:'plan',source:'contractor-mep',page:2,planSheet:'plumbing',
 water:kind==='water',drain:kind!=='water',positionInferred:true,dimensionsInferred:true,...extra
});
const stack=(label,roomId,pdf,he,en,extra={})=>({
 id:`water-${label}`,label,roomId,kind:'stack',pdf,height:.05,he,en,
 evidence:[],status:'plan',source:'contractor-mep',page:2,planSheet:'plumbing',
 water:false,drain:true,positionInferred:true,dimensionsInferred:true,normal:[0,1],...extra
});

export const CONTRACTOR_PLUMBING_POINTS=[
 pw('P-MANIFOLD','living','water','entry-east',125,-1,1.1,'מחלק מים בכניסה (חם/קר ø16)','Entrance water manifold (hot/cold ø16)',{planSymbol:'manifold',width:.22,boxHeight:.28}),
 pw('P-TERRACE-TAP','terrace','water','patio-west',280,-1,.9,'ברז מרפסת','Terrace faucet',{planSymbol:'terrace-faucet'}),
 pw('P-DW-DRAIN','kitchen','drain','wet-north',1105,-1,.15,'ניקוז / הכנה למדיח כלים','Dishwasher drain / prep',{diameter:50,slope:2,planSymbol:'dishwasher'}),
 pw('P-WASHER-DRAIN','laundry','drain','utility-east',400,-1,.4,'ניקוז למכונת כביסה','Washing-machine drain',{diameter:50,slope:2,planSymbol:'washer-drain'}),
 pw('P-ACD-LIV','living','ac-drain','north',780,1,.08,'הכנה לניקוז מזגן בסלון ø40','Living AC drainage prep ø40',{diameter:40,slope:1,planSymbol:'ac-drain'}),
 pw('P-ACD-MASTER','master','ac-drain','bed-b-south',740,1,.08,'הכנה לניקוז מזגן בחדר ההורים ø40','Master AC drainage prep ø40',{diameter:40,slope:1,planSymbol:'ac-drain'}),
 pw('P-ACD-BED-B','bedroom-b','ac-drain','bed-b-south',700,-1,.08,'הכנה לניקוז מזגן בחדר 2 ø40','Bedroom 2 AC drainage prep ø40',{diameter:40,slope:1,planSymbol:'ac-drain'}),
 pw('P-ACD-BED-C','bedroom-c','ac-drain','bedroom-c-east',850,-1,.08,'הכנה לניקוז מזגן בחדר העבודה ø40','Office AC drainage prep ø40',{diameter:40,slope:1,planSymbol:'ac-drain'}),
 pw('P-ACD-SAFE','safe-room','ac-drain','safe-west',620,1,.05,'התקן בקיר ממ״ד לניקוז מזגן ø32 בגובה מילוי רצפה','Mamad wall AC drain device ø32 at floor-fill height',{diameter:32,slope:1,planSymbol:'mamad-ac-drain'}),
 stack('P-STACK-1','ensuite',[620,700],'קולטן 1 ø110 — רחצת הורים','Stack 1 ø110 — en suite',{diameter:110,stackId:1}),
 stack('P-STACK-2','bathroom',[1060,450],'קולטן 2 ø110 — רחצה / שירות','Stack 2 ø110 — bathroom / utility',{diameter:110,stackId:2}),
 stack('P-STACK-3','powder',[860,360],'קולטן 3 ø110 — שירותי אורחים','Stack 3 ø110 — guest WC',{diameter:110,stackId:3}),
 stack('P-STACK-22','living',[1220,100],'קולטן 22 ø110 — מחוץ לכניסה','Stack 22 ø110 — outside entrance',{diameter:110,stackId:22}),
 stack('P-STACK-16','garden',[1000,930],'קולטן 16 — שפת הדירה','Stack 16 — apartment edge',{diameter:110,stackId:16}),
 stack('P-RAIN','garden',[1200,80],'צמג ø160 — ניקוז גשם','Rainwater stack ø160',{diameter:160,stackId:'rain'}),
 stack('P-AC-SHAFT','garden',[1180,120],'צנג ø110 — פיר ניקוז מזגנים','AC drainage shaft ø110',{diameter:110,stackId:'ac-shaft'})
];

// Clear plan-vs-photo / plan-vs-model mismatches for the owner report UI.
export const CONTRACTOR_MEP_DISCREPANCIES=[
 {
  id:'intercom-location',
  system:'electrical',
  severity:'location-mismatch',
  he:'אינטרקום: התוכנית מסמנת הכנה בכניסה; בצילום נראית שפופרת בחדר ההורים (M01).',
  en:'Intercom: plan marks an entrance prep; photos show a handset in the main bedroom (M01).',
  plan:'P-ENTRY-INTERCOM',
  photos:['/house/survey-155/master-electrical.jpg','/house/photos/photo-6.jpg'],
  photoIds:['M01']
 },
 {
  id:'master-bedside-height',
  system:'electrical',
  severity:'height-mismatch',
  he:'חדר הורים: התוכנית מציינת אשכולות ליד המיטה ב־h=60; במודל M02/M03 מסומנים כ־50 ס״מ לפי הצילום.',
  en:'Master: plan lists bedside clusters at h=60; model M02/M03 sit near 50 cm from the photo inventory.',
  plan:'P-M-SW-L',
  photos:['/house/survey-155/master-electrical.jpg','/house/photos/photo-6.jpg'],
  photoIds:['M02','M03']
 },
 {
  id:'slider-switch-count',
  system:'electrical',
  severity:'missing-in-photos',
  he:'ליד הוויטרינה התוכנית מראה בנק מפסקים רחב יותר; בסקר הצילומים מופיעים רק L04 ו־L05.',
  en:'At the slider the plan shows a wider switch bank; the photo survey only places L04 and L05.',
  plan:'P-SW-PATIO-A',
  photos:['/house/electrical/frame-3.jpg'],
  photoIds:['L04','L05']
 },
 {
  id:'living-media-cluster',
  system:'electrical',
  severity:'ambiguous',
  he:'קיר המדיה בסלון בתוכנית: מספר שקעים + TV/תקשורת; בצילום living-302046 נראים בעיקר L01–L03 (שתי קופסאות עליונות ויציאת כבלים).',
  en:'Living media wall on plan: several outlets + TV/data; living-302046 mainly shows L01–L03 (two upper boxes and a low cable opening).',
  plan:'P-TV-LIV',
  photos:['/house/electrical/living-302046.jpg','/house/electrical/frame-4.5.jpg'],
  photoIds:['L01','L02','L03']
 },
 {
  id:'fridge-height',
  system:'electrical',
  severity:'height-mismatch',
  he:'שקע מקרר בתוכנית h≈170; המועמד בצילום K01 מסומן בגובה ≈145 ס״מ.',
  en:'Fridge outlet on plan is h≈170; photo candidate K01 is marked near 145 cm.',
  plan:'P-FRIDGE',
  photos:['/house/photos/photo-2.jpg'],
  photoIds:['K01']
 },
 {
  id:'laundry-outlet-height',
  system:'electrical',
  severity:'height-mismatch',
  he:'שקעי כביסה/מייבש בתוכנית h≈160; U01/U02 מהצילום מסומנים ב־≈130 ס״מ ליד החלון.',
  en:'Washer/dryer outlets on plan are h≈160; photo points U01/U02 are ≈130 cm by the window.',
  plan:'P-LAUNDRY-W',
  photos:['/house/electrical/frame-9.5.jpg'],
  photoIds:['U01','U02']
 },
 {
  id:'terrace-faucet-unseen',
  system:'plumbing',
  severity:'missing-in-photos',
  he:'ברז מרפסת מסומן בתוכנית האינסטלציה; לא זוהה בבירור בצילומי המרפסת/הגינה.',
  en:'Terrace faucet is marked on the plumbing plan; it is not clearly identified in terrace/garden photos.',
  plan:'P-TERRACE-TAP',
  photos:['/house/electrical/terrace.jpg','/house/garden/reference-1.jpg'],
  photoIds:[]
 },
 {
  id:'manifold-vs-meters',
  system:'plumbing',
  severity:'location-mismatch',
  he:'מחלק מים פנים־דירתי מסומן ליד הכניסה; מוני המים מצולמים בארון המשותף מחוץ לדלת 4.',
  en:'An in-unit water manifold is marked near the entrance; water meters are photographed in the common cabinet outside door 4.',
  plan:'P-MANIFOLD',
  photos:['/house/entry-services/298252.jpg'],
  photoIds:[]
 },
 {
  id:'bedroom-ac-units',
  system:'plumbing',
  severity:'ambiguous',
  he:'הכנות ניקוז מזגן ø40 מופיעות בכמה חדרי שינה; בסקר 155 מתועדים מזגנים עיליים בעיקר בחדר ההורים ובחדר העבודה, והסלון ממוזג במיני־מרכזי.',
  en:'AC drain preps ø40 appear in several bedrooms; survey 155 documents wall splits mainly in master and office, while living uses mini-central.',
  plan:'P-ACD-BED-B',
  photos:['/house/photos/photo-9.jpg','/house/survey-155/338862.jpg'],
  photoIds:[]
 },
 {
  id:'concealed-stacks',
  system:'plumbing',
  severity:'missing-in-photos',
  he:'קולטנים ופירים (1/2/3/22, צמג, צנג) מסומנים בתוכנית; בתוך החדרים אינם נראים בצילומים (צפוי לצנרת סמויה).',
  en:'Stacks and shafts (1/2/3/22, rain, AC) are on the plan; they are not visible in room photos (expected for concealed piping).',
  plan:'P-STACK-2',
  photos:['/house/entry-services/298243.jpg'],
  photoIds:[]
 }
];

export const CONTRACTOR_MEP_UNREADABLE=[
 {he:'מספרי מעגלים קטנים באזור המסדרון/רחצה בגיליון החשמל',en:'Small circuit numbers in the hall/bath zone of the electrical sheet'},
 {he:'חלק מתוויות מכשירי המטבח והגבהים הצפופים ליד הכיור',en:'Some crowded kitchen appliance callouts and heights near the sink'},
 {he:'הבחנה מדויקת בין סמלי TL / FB / TV באשכולות המדיה',en:'Exact TL / FB / TV glyph distinction inside media clusters'},
 {he:'הערות עבריות בשולי ימין של גיליון החשמל (דחיסת צילום טלפון)',en:'Hebrew margin notes on the right of the electrical sheet (phone compression)'},
 {he:'פירוט מלא בתוך תווית ניקוז הממ״ד מעבר ל־ø32 / גובה מילוי רצפה',en:'Full mamad AC-drain callout beyond the readable ø32 / floor-fill core'},
 {he:'בלוק כותרת/מקרא בתחתית צילום הטלפון — חתוך או כהה',en:'Title/legend block at the bottom of the phone crop — clipped or dark'}
];

export function placeContractorWallPoint(o,point,walls){
 const w=walls.find(w=>w.id===o.wallId);if(!w)throw Error(`Missing contractor MEP wall ${o.wallId}`);
 const vertical=Math.abs(w.a[0]-w.b[0])<.001,along=vertical?point(606,o.along)[1]:point(o.along,45.7)[0],offset=o.side*(w.thickness/2+(o.drain?.08:.033));
 const position=vertical?[w.a[0]+offset,o.height,along]:[along,o.height,w.a[1]+offset],normal=vertical?[o.side,0]:[0,o.side];
 const electrical=['outlet','control','preparation','intercom'].includes(o.kind);
 return {...o,position,normal,vertical,width:o.width||(o.drain?.07:.09),depth:o.drain?.05:.018,boxHeight:o.boxHeight||(o.drain?.07:.085),electrical,dimensionsInferred:true,positionInferred:true};
}

export function createContractorElectricalLayout(point,walls){
 return CONTRACTOR_ELECTRICAL_POINTS.map(o=>placeContractorWallPoint(o,point,walls));
}

export function createContractorLightingLayout(point,walls){
 return CONTRACTOR_LIGHTING_POINTS.map(o=>{
  let position,normal=[0,0],vertical=false;
  if(o.mount==='ceiling'){const [x,z]=point(...o.pdf);position=[x,o.height,z];}
  else {const placed=placeContractorWallPoint(o,point,walls);position=placed.position;normal=placed.normal;vertical=placed.vertical;}
  return {...o,kind:'lighting',lighting:true,position,normal,vertical};
 });
}

export function createContractorPlumbingLayout(point,walls){
 return CONTRACTOR_PLUMBING_POINTS.map(o=>{
  if(o.pdf){const [x,z]=point(...o.pdf);return {...o,position:[x,o.height,z],normal:o.normal||[0,1],vertical:false,width:o.width||.12,depth:.12,boxHeight:o.boxHeight||.12};}
  return placeContractorWallPoint(o,point,walls);
 });
}

export const contractorMepVisible=(p,settings)=>settings.showElectrical!==false&&settings.showContractorMep!==false&&(p.water||p.drain?settings.showWater!==false:true);
