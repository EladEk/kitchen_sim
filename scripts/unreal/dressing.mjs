import * as T from 'three';
import {ISLAND,ROOM} from '../../src/model.mjs';

// Optional visual layer. No changes to cabinetry, openings or source survey.
export function dressIsland(root) {
  const group=new T.Group();
  root.add(group);
  const top=ROOM.worktop/1000,mid=(ISLAND.x+ISLAND.width/2)/1000,z=(ISLAND.z+ISLAND.depth/2)/1000;
  const finish=(color,roughness,metalness=0)=>new T.MeshStandardMaterial({color,roughness,metalness});
  const charcoal=finish('#262927',.34,.46),bronze=finish('#bf9260',.27,.84),ivory=finish('#e8dece',.29);
  const ceramic=finish('#667466',.28),wood=finish('#855739',.63);
  wood.userData.surfaceKind='wood';
  const diffuser=finish('#f5e3b9',.52);
  diffuser.emissive.set('#fce1af');
  const mesh=(geo,m,x,y,d)=>{
    const o=new T.Mesh(geo,m);
    o.position.set(x,y,d);
    o.userData.dressing=true;
    group.add(o);
    return o;
  };
  const turn=(points,m,x,y,d)=>mesh(new T.LatheGeometry(points.map(p=>new T.Vector2(...p)),48),m,x,y,d);
  for (const x of [mid-.76,mid,mid+.76]) {
    const bottom=1.825;
    const ceiling=ROOM.height/1000,h=ceiling-bottom-.16;
    mesh(new T.CylinderGeometry(.0028,.0028,h,8),charcoal,x,ceiling-h/2,z);
    mesh(new T.CylinderGeometry(.06,.06,.024,28),charcoal,x,ceiling-.012,z);
    turn([[.009,.18],[.023,.18],[.023,.14],[.059,.132],[.094,.116],[.126,.087],[.147,.046],[.154,.003],[.152,0]],charcoal,x,bottom,z);
    turn([[.152,.002],[.144,.04],[.121,.08],[.092,.105],[.052,.12],[.009,.12]],ivory,x,bottom,z);
    mesh(new T.TorusGeometry(.152,.002,8,48),bronze,x,bottom,z).rotation.x=Math.PI/2;
    mesh(new T.CylinderGeometry(.024,.024,.009,28),bronze,x,bottom+.155,z);
    mesh(new T.SphereGeometry(.045,24,12),diffuser,x,bottom+.028,z);
  }
  const x=mid-.61,d=z+.02;
  turn([[0,0],[.236,0],[.245,.006],[.247,.023],[.24,.024],[.234,.012],[0,.012]],wood,x,top,d);
  turn([[0,0],[.061,0],[.078,.025],[.09,.106],[.082,.151],[.041,.194],[.039,.231],
    [.032,.231],[.034,.193],[.072,.14],[.045,.014],[0,.014]],ceramic,x-.05,top+.012,d);
  for(let i=0;i<3;i++)turn([[0,0],[.044,0],[.06,.022],[.072,.054],[.068,.056],[.055,.025],[.039,.005],[0,.005]],ivory,x+.128,top+.012+i*.018,d+.032);
  const twig=finish('#59482e',.94),leaves=['#6c7941','#526439','#758854','#485c34'].map(c=>finish(c,.81));
  for(let i=0;i<8;i++) {
    const a=i*2.4,h=.47+.11*Math.sin(i*4.3);
    const start=new T.Vector3(x-.05,top+.19,d);
    const path=new T.QuadraticBezierCurve3(start,start.clone().add(new T.Vector3(.02*Math.cos(a),.19,0)),
      new T.Vector3(x-.05+.19*Math.cos(a),top+h,d+.18*Math.sin(a)));
    mesh(new T.TubeGeometry(path,9,.0017,5,false),twig,0,0,0);
    for(let j=0;j<7;j++){
      const p=path.getPoint(.3+j*.11),angle=a+(j%2?1.1:-1.1);
      const axis=new T.Vector3(Math.cos(angle),.4+Math.sin(j)*.32,Math.sin(angle)).normalize();
      p.addScaledVector(axis,.037);
      const leaf=mesh(new T.SphereGeometry(1,8,5),leaves[(i+j)%4],p.x,p.y,p.z);
      leaf.scale.set(.043,.0025,.014);
      leaf.quaternion.setFromUnitVectors(new T.Vector3(1,0,0),axis);
    }
  }
}
