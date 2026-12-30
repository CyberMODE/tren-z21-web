// node test/azar_circula.js [veces] [semilla]   trenes al azar por circuitos propuestos: sin saltos, sin tocarse y sin paradas sin motivo
"use strict";
const T=require("../web/trazado.js"),V=require("../web/vias.js"),C=require("../web/circula.js"),O=require("../web/obrero.js");
const veces=+process.argv[2]||12;let r=+process.argv[3]||5;const az=k=>(r=(r*48271)%2147483647)%k;
let mal=0,n=0,puestos=0,mm=0,esperas=0;const ver={},ok=(c,t)=>{n++;if(!c){mal++;const k=t.split(":")[0];ver[k]=(ver[k]||0)+1;if(ver[k]<4)console.log("MAL",t)}};
const caja=c=>[[-1,-1],[1,-1],[1,1],[-1,1]].map(([u,v])=>T.componer([c.x,c.y,c.a],[u*c.largo/2,v*7,0]));
function pisan(p,q){if(Math.abs(p.z-q.z)>30||Math.hypot(p.x-q.x,p.y-q.y)>(p.largo+q.largo)/2+20)return false;const A=caja(p),B=caja(q);for(const l of[A,B])for(let i=0;i<2;i++){const e=[l[i+1][0]-l[i][0],l[i+1][1]-l[i][1]],a=A.map(k=>k[0]*e[0]+k[1]*e[1]),b=B.map(k=>k[0]*e[0]+k[1]*e[1]);if(Math.max(...a)<=Math.min(...b)||Math.max(...b)<=Math.min(...a))return false}return true}
for(let v=0;v<veces;v++){const sis=["fleischmann","kato","peco-setrack"][v%3],s=V.find(x=>x.id===sis),por=Object.fromEntries(s.piezas.map(p=>[p.r,p]));
 for(const p of O.busca({sis,inv:{},ancho:1000+az(900),alto:600+az(400),plantas:1+az(2),comprar:true,semilla:1+az(99)}).propuestas){
  const l=p.piezas.map(q=>{const f=T.forma(por[q.r],{espejo:!!q.e}),t=por[q.r].t,z=q.z||0;return{t,p:[q.x,q.y,q.a],f,z:f.puertos.map((_,i)=>i&&!"dxp".includes(t)?z+f.rutas[0].largo*(q.pe||0)/100:z)}}),u=T.uniones(l,{dz:3}).uniones,m=C.crea(l,u);
  for(const x of m.tramos())for(let i=1;i<x.piezas.length;i++)ok(u.some(k=>k[0]===x.piezas[i]&&k[2]===x.piezas[i-1]||k[2]===x.piezas[i]&&k[0]===x.piezas[i-1]),"tramo sin orden: "+sis+" "+p.tipo);
  const mv=l.map((_,i)=>i).filter(i=>m.posiciones(i)>1),ts=[];
  for(let i=0;i<4;i++){const t=m.pon({largos:[110,...Array(az(4)).fill(az(2)?165:85)],pieza:az(l.length),ruta:0,s:az(150),sentido:az(2)?1:-1});if(t){puestos++;t.pide=60+az(200);t.vuelve=true;ts.push(t)}}
  const donde=()=>ts.map(t=>m.coches(t));let a=donde();const quieto=ts.map(()=>0);
  for(let i=0;i<1200;i++){const dt=.012+az(60)/1000;m.avanza(dt);if(mv.length&&!az(50)){const k=mv[az(mv.length)];m.mueve(k,az(m.posiciones(k)))}if(ts.length&&!az(150))m.invierte(ts[az(ts.length)]);
   const b=donde(),q=`${sis} ${p.tipo} v${v} i${i}`;b.forEach((c,k)=>c.forEach((x,j)=>ok(Math.hypot(x.x-a[k][j].x,x.y-a[k][j].y)<=260*dt*1.1+1,"salto: "+q)));
   if(i%4===0)for(let k=0;k<ts.length;k++){for(let j=k+1;j<ts.length;j++)ok(!b[k].some(x=>b[j].some(y=>pisan(x,y))),"se tocan: "+q);for(let j=0;j<b[k].length;j++)for(let h=j+2;h<b[k].length;h++)ok(!pisan(b[k][j],b[k][h]),"se pisa a sí mismo: "+q)}
   ts.forEach((t,k)=>{if(t.motivo==="tren"&&!t.v){esperas++;const h=m.camino(t),y=ts.flatMap((o,j)=>j===k?[]:m.camino(o)),cerca=(e,l)=>l.some(d=>Math.hypot(d[0]-e[0],d[1]-e[1])<75);ok(cerca(h[0],y)||cerca(h.at(-1),y)||cerca(h[0],h.slice(12))||cerca(h.at(-1),h.slice(0,-12)),"parada sin nadie cerca: "+q)}});a=b}
  for(const t of ts)mm+=m.recorrido(t)}}
if(!puestos||mm<1e5){mal++;console.log("MAL apenas han circulado",puestos,mm)}
console.log(mal?`${mal} fallos de ${n} ${JSON.stringify(ver)}`:`Todo bien: ${n}`,`· ${puestos} trenes, ${(mm/1e6).toFixed(1)} km, ${esperas} esperas`);process.exit(mal?1:0);
