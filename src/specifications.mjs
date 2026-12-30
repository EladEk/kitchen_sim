import {getModule} from './model.mjs';
import {HOOD} from './appliances.mjs';
// Factual transcription of the uploaded technical order. This is deliberately
// separate from drawing geometry: conflicting order dimensions never resize it.
export const ORDER={number:'168947',drawing:'167968',date:'15.10.2026',laminate:'ZA01SM',interior:'Graphite grey',interiorHe:'אפור גרפיט',interiorPreview:'#4b4f52',lowerHandle:'Integral_D_ZAFRAN+FOR',upperHandle:'Touch',plinthHeight:120,plinthFinish:'Aluminium-look',carcass:'Plywood',back:'Plywood',drawerBase:'White coated board',drawerHardware:'Anise',hinges:'Blum soft-close',islandBackThickness:18};
export const SPEC_SOURCES=[
 {id:'order-materials',name:'Order · materials',he:'הזמנה · חומרים',page:1},
 {id:'order-pantry',name:'Order · pantry & return',he:'הזמנה · מזווה והקיר הקצר',page:2},
 {id:'order-base',name:'Order · sink & bases',he:'הזמנה · כיור ותחתונים',page:3},
 {id:'order-oven',name:'Order · drawers & oven',he:'הזמנה · מגירות ותנור',page:4},
 {id:'order-uppers-a',name:'Order · upper units A',he:'הזמנה · עליונים א׳',page:5},
 {id:'order-uppers-b',name:'Order · upper units B',he:'הזמנה · עליונים ב׳',page:6},
 {id:'order-island',name:'Order · island drawers',he:'הזמנה · מגירות האי',page:7}
];
// The original order above is kept as an archive. The production schedule
// supersedes it, with the owner's ceiling revision taking priority on sheet 3.
export const PRODUCTION_FINISH={front:'0564',inside:'3160',plinth:'black',date:'27.12.2026'};
export const SPEC_CONFLICTS=[
 {id:'fridge-upper',source:'order-pantry',en:'The revised elevation replaces the 48 cm upper cabinets on sheet 3 with 82 cm units and a 4 cm ceiling strip.',he:'העדכון לקיר המקרר מחליף את העליונים בגובה 48 ס״מ בעמוד 3 בארונות בגובה 82 ס״מ ובסגירה של 4 ס״מ עד לתקרה.'},
 {id:'island-end',source:'order-island',en:'The 90 cm top overhangs the back by 30 cm. The 61 cm ends project 1 cm beyond the back. The joint is illustrative.',he:'שיש האי בעומק 90 ס״מ בולט 30 ס״מ מעבר לגב. דפנות בעומק 61 ס״מ בולטות סנטימטר מעבר לגב. פרט החיבור להמחשה.'},
 {id:'corner',source:'order-base',en:'The two blind corner allowances, 649 and 647 mm, are calculated from the measured wall lengths and the drawn units.',he:'מידות הפינה הסגורה, 649 ו־647 מ״מ, חושבו מאורכי הקירות וממידות היחידות שבשרטוט.'}
];
const notes={
 'drawers-90':[2,'Three drawer fronts, 19, 28 and 30 cm from the top.','שלוש חזיתות מגירה בגובה 19, 28 ו־30 ס״מ מלמעלה.'],
 sink:[2,'Two doors below a flush SCHOCK Vegas 70 sink.','שתי דלתות מתחת לכיור SCHOCK Vegas 70 בהתקנה שטוחה.'],
 dishwasher:[2,'Integrated dishwasher beside the sink and induction unit.','מדיח אינטגרלי בין הכיור לכיריים.'],
 hob:[2,'Siemens EX875LYV1E induction. Drawer depths are 50, 45 and 50 cm, with a vent in the black plinth.','כיריים אינדוקציה Siemens EX875LYV1E. עומקי מגירות 50, 45 ו־50 ס״מ ופתח אוורור בצוקל השחור.'],
 pullout:[2,'Bottle carriage with a separate shallow pull-out.','עגלת בקבוקים ונשלף נמוך נפרד.'],
 'storage-57':[2,'Hinged door with two deep drawers behind it.','דלת ושתי מגירות גבוהות פנימיות.'],
 oven:[2,'Two drawers of 30 and 28 cm from the floor, oven, 48 cm HL lift front and top door. A 4.2 cm closure meets the soffit.','שתי מגירות בגובה 30 ו־28 ס״מ מלמטה, תנור, קלפה HL בגובה 48 ס״מ ודלת עליונה. סגירה של 4.2 ס״מ עד להנמכה.'],
 fridge:[3,'Clear opening 102 × 190.1 cm. Two 82 cm upper fronts and 4 cm ceiling strip.','פתח נטו 102 × 190.1 ס״מ. זוג חזיתות עליונות בגובה 82 ס״מ וסגירה של 4 ס״מ לתקרה.'],
 pantry:[3,'Four deep internal drawers below the upper door. Cabinet body 262 cm on a 12 cm plinth. Drawer spacing is illustrative.','ארבע מגירות גבוהות מאחורי הדלת התחתונה. גוף 262 ס״מ על צוקל 12 ס״מ. המרווחים בין המגירות להמחשה.'],
 'drawers-60':[3,'Single front with shallow, deep and shallow inner drawers.','חזית אחת ושלוש מגירות פנימיות, נמוכה, גבוהה ונמוכה.'],
 mixer:[3,'Hinged door with mixer lift. The mechanism travel is illustrative.','דלת עם מנגנון הרמה למיקסר. מהלך המנגנון להמחשה.'],
 'island-0':[4,'Three wire baskets and three white side vents.','שלוש סלסלות רשת ושלושה פתחי אוורור לבנים בדופן.'],
 'island-1':[4,'Three drawers with a cutlery drawer on top.','שלוש מגירות, העליונה לסכו״ם.'],
 'island-2':[4,'Three drawers with a cutlery drawer on top.','שלוש מגירות, העליונה לסכו״ם.']
};
export function getSpecification(id){
 const m=getModule(id);
 if(!m)return null;
 const note=id===HOOD.cabinetId?[2,'Elica BOXIN LX 90 centred over the hob. Two doors and a shelf with a duct opening.','קולט Elica BOXIN LX 90 ממורכז מעל הכיריים, שתי דלתות ומדף עם פתח לצינור.']:
  m.type==='upper'?[2,'Two fronts with a lower finger grip. Body height 788 mm, depth 350 mm plus front.','שתי דלתות בפתיחה מלמטה. גובה גוף 788 מ״מ ועומק 350 מ״מ בתוספת דלת.']:notes[id];
 if(!note)return null;
 const [page,en,he]=note,w=m.bayWidth||m.w;
 return {page,status:['mixer','pantry'].includes(id)?'inferred':'confirmed',
  en:`Sheet ${page} · ${w} mm wide. ${en}`,he:`עמוד ${page} · רוחב ${w} מ״מ. ${he}`};
}
