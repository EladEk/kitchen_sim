import test from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync,existsSync} from 'node:fs';
import {ELECTRICAL_LAYOUT,WATER_LAYOUT,LIGHTING_LAYOUT,WALLS,DOORS,WINDOWS,normalizeHomeSettings} from './home-model.mjs';
import {CONTRACTOR_ELECTRICAL_POINTS,CONTRACTOR_PLUMBING_POINTS,CONTRACTOR_LIGHTING_POINTS,CONTRACTOR_MEP_DISCREPANCIES,CONTRACTOR_MEP_UNREADABLE,CONTRACTOR_MEP_SOURCE} from './contractor-mep.mjs';
import {servicePlacementIssues} from './service-placement.mjs';
import {electricalVisible} from './home-electrical.mjs';
import {waterVisible} from './home-water.mjs';
import {lightingVisible} from './home-lighting.mjs';
import {HOUSE_SOURCES} from './home-products.mjs';
import {designEvidence} from './design-evidence.mjs';

test('contractor plan assets and source gallery are registered',()=>{
 assert(existsSync(new URL('../public/house/contractor-plans/electrical-lighting-apt4.jpg',import.meta.url)));
 assert(existsSync(new URL('../public/house/contractor-plans/plumbing-ac-drainage-apt4.jpg',import.meta.url)));
 const provenance=JSON.parse(readFileSync(new URL('../public/house/contractor-plans/provenance.json',import.meta.url),'utf8'));
 assert.equal(provenance.apartment,4);assert.equal(provenance.building,'4102');
 assert.equal(HOUSE_SOURCES.find(s=>s.id==='contractor-mep')?.id,CONTRACTOR_MEP_SOURCE.id);
 assert.equal(CONTRACTOR_MEP_SOURCE.pages.length,2);
});

test('photo electrical inventory stays intact while plan points are merged',()=>{
 assert.equal(ELECTRICAL_LAYOUT.photoCount,56);
 assert.equal(ELECTRICAL_LAYOUT.planCount,CONTRACTOR_ELECTRICAL_POINTS.length);
 assert.equal(ELECTRICAL_LAYOUT.points.length,56+CONTRACTOR_ELECTRICAL_POINTS.length);
 assert(ELECTRICAL_LAYOUT.points.every(p=>p.position.every(Number.isFinite)));
 assert(ELECTRICAL_LAYOUT.points.filter(p=>p.status==='plan').every(p=>p.source==='contractor-mep'));
 assert.equal(designEvidence(ELECTRICAL_LAYOUT.points.find(p=>p.status==='plan')).basis,'plan');
});

test('contractor plumbing adds manifold, terrace faucet, AC drains and stacks',()=>{
 assert.equal(WATER_LAYOUT.photoCount,12);
 assert.equal(WATER_LAYOUT.planCount,CONTRACTOR_PLUMBING_POINTS.length);
 for(const id of ['water-P-MANIFOLD','water-P-TERRACE-TAP','water-P-ACD-SAFE','water-P-STACK-1','water-P-STACK-2'])assert(WATER_LAYOUT.points.some(p=>p.id===id),id);
 const mamad=WATER_LAYOUT.points.find(p=>p.id==='water-P-ACD-SAFE');
 assert.equal(mamad.diameter,32);assert.equal(mamad.kind,'ac-drain');
 assert(WATER_LAYOUT.points.filter(p=>p.status==='plan').every(p=>p.position.every(Number.isFinite)));
});

test('contractor lighting replaces temporary simulator lamps and adds dining/wall fixtures',()=>{
 assert.equal(LIGHTING_LAYOUT.points.filter(p=>p.simulation).length,0);
 assert.equal(LIGHTING_LAYOUT.planCount,CONTRACTOR_LIGHTING_POINTS.length);
 for(const id of ['lighting-P-DIN','lighting-P-HALL-1','lighting-P-BATH-MIRROR','lighting-P-BED-A'])assert(LIGHTING_LAYOUT.points.some(p=>p.id===id),id);
});

test('plan MEP points stay clear of openings and can be toggled off',()=>{
 const openings=[...DOORS,...WINDOWS];
 for(const p of [...ELECTRICAL_LAYOUT.points,...WATER_LAYOUT.points].filter(p=>p.status==='plan'))assert.deepEqual(servicePlacementIssues(p,WALLS,openings),[],p.id);
 const off=normalizeHomeSettings({showContractorMep:false});
 assert(ELECTRICAL_LAYOUT.points.filter(p=>p.status==='plan').every(p=>!electricalVisible(p,off)));
 assert(WATER_LAYOUT.points.filter(p=>p.status==='plan').every(p=>!waterVisible(p,off)));
 assert(LIGHTING_LAYOUT.points.filter(p=>p.status==='plan').every(p=>!lightingVisible(p,off)));
});

test('discrepancy list covers intercom, heights, terrace faucet and unreadables',()=>{
 for(const id of ['intercom-location','master-bedside-height','laundry-outlet-height','terrace-faucet-unseen','manifold-vs-meters'])assert(CONTRACTOR_MEP_DISCREPANCIES.some(d=>d.id===id),id);
 assert(CONTRACTOR_MEP_UNREADABLE.length>=4);
 assert(CONTRACTOR_MEP_DISCREPANCIES.every(d=>d.photos.length&&d.severity&&(d.he||d.en)));
});
