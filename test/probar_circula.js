// node test/probar_circula.js   trenes que circulan por un dibujo: camino, desvíos, topes, choques y marcha atrás
"use strict";
const T=require("../web/trazado.js"),V=require("../web/vias.js"),C=require("../web/circula.js");
const S=Object.fromEntries(V.map(s=>[s.id,Object.fromEntries(s.piezas.map(p=>[p.r,p]))]));
let mal=0,n=0;const ok=(c,t)=>{n++;if(!c){mal++;console.log("MAL",t)}},cerca=(a,b,t,e=.5)=>ok(Math.abs(a-b)<=e,`${t}: ${a} ≠ ${b}`);
// Monta piezas seguidas: [ref, espejo, puerto de entrada, puerto de salida], o {de:[pieza,puerto]} para seguir desde otro sitio.
function monta(sis,l,z0=0,pe=0){const ps=[];let q=[0,0,0],z=z0;for(const m of l){if(m.de){const[i,k]=m.de;q=T.componer(ps[i].p,ps[i].f.puertos[k]);z=ps[i].z[k];continue}
  const[r,e,a=0,b=1]=m,s=S[sis][r],f=T.forma(s,{espejo:!!e,fin:m[4]}),p=T.colocar(f,a,q);const L=f.rutas[0].largo,sube=s.t==="r"||s.t==="c"?L*pe/100:0;ps.push({t:s.t,p,f,z:f.puertos.map((_,i)=>i===a?z:z+sube)});z+=sube;q=f.puertos[b]?T.componer(p,f.puertos[b]):null}return ps}
const crea=ps=>C.crea(ps,T.uniones(ps.map(({p,f,z})=>({p,f,z})),{dz:3}).uniones);
const anda=(m,s,dt=.02)=>{for(let t=0;t<s-1e-9;t+=dt)m.avanza(dt)};
const sano=(m,t)=>{for(const x of m.trenes)for(const c of m.coches(x))ok([c.x,c.y,c.a,c.z].every(Number.isFinite),t+": pose no finita")};
const oval=[...Array(2)].flatMap(()=>[["9100"],["9100"],...Array(4).fill(["9120"])]),Lov=4*222+2*Math.PI*192;

{ // Una vuelta entera: vuelve al mismo sitio, y las distancias entre coches se mantienen.
 const m=crea(monta("fleischmann",oval)),t=m.pon({largos:[100,120,120],pieza:0,ruta:0,s:200,sentido:1});ok(t,"cabe en el óvalo");
 const a=m.coches(t);ok(a.length===3,"tres coches");cerca(a[0].x,150,"loco: morro en 200, centro en 150");cerca(a[0].y,0,"loco en la recta");cerca(Math.abs(T.gira(a[0].a)),0,"loco mira adelante");
 t.pide=100;t.v=100;let d=0;const v0=m.recorrido(t);anda(m,Lov/100);cerca(m.recorrido(t)-v0,Lov,"distancia recorrida",3);const b=m.coches(t);
 cerca(Math.hypot(b[0].x-a[0].x,b[0].y-a[0].y),Math.abs(m.recorrido(t)-v0-Lov),"tras una vuelta, en el mismo sitio",1.5);
 for(let i=0;i<200;i++){m.avanza(.05);const c=m.coches(t);for(let k=1;k<3;k++){const h=Math.hypot(c[k].x-c[k-1].x,c[k].y-c[k-1].y);ok(h>95&&h<=(k===1?110:120)+C.HUECO+.5,"separación entre coches "+h)}}
 // Marcha atrás: el último coche pasa a ir delante, sin saltos.
 const e=m.coches(t);t.pide=0;t.v=0;m.invierte(t);const g=m.coches(t);for(let k=0;k<3;k++)cerca(Math.hypot(g[k].x-e[k].x,g[k].y-e[k].y),0,"al invertir no salta",.6);
 t.pide=80;anda(m,3);const h=m.coches(t);ok(Math.hypot(h[2].x-e[2].x,h[2].y-e[2].y)>50,"va hacia atrás");sano(m,"óvalo")}
{ // Aceleración: no llega de golpe y no se pasa.
 const m=crea(monta("fleischmann",oval)),t=m.pon({largos:[100],pieza:0,ruta:0,s:150,sentido:1});t.pide=150;m.avanza(.02);ok(t.v>0&&t.v<150,"arranca poco a poco");anda(m,6);cerca(t.v,150,"llega a lo pedido",1e-6);t.pide=0;m.avanza(.02);ok(t.v>0,"frena poco a poco");anda(m,6);cerca(t.v,0,"para",1e-9)}
{ // Vía muerta con topera y extremo suelto: para antes de salirse, y lo dice.
 for(const fin of["b","s"]){const m=crea(monta("fleischmann",fin==="b"?[["9100"],["9100"],["9116"]]:[["9100"],["9100"]])),t=m.pon({largos:[100,100],pieza:0,ruta:0,s:210,sentido:1});t.pide=300;t.v=300;anda(m,5);cerca(t.v,0,"parado al final "+fin,1e-9);ok(t.motivo==="fin","motivo fin "+t.motivo);
  const x=m.coches(t)[0],p=x.x+50,L=444+(fin==="b"?57.5:0);ok(p<=L+.01&&p>L-20,"morro junto al final: "+p);m.invierte(t);ok(!t.motivo,"al invertir se borra el motivo");t.pide=300;anda(m,5);ok(t.motivo==="fin","llega al otro extremo");const y=Math.min(...m.coches(t).map(c=>c.x))-50;ok(y>=-.01&&y<20,"cola en el otro extremo "+y)}}
{ // Vaivén: vuelve solo.
 const m=crea(monta("fleischmann",[["9100"],["9100"],["9100"]])),t=m.pon({largos:[100],pieza:0,ruta:0,s:150,sentido:1});t.pide=200;t.vuelve=true;let mx=0,mn=1e9;for(let i=0;i<3000;i++){m.avanza(.02);const x=m.coches(t)[0].x;mx=Math.max(mx,x);if(i>1500)mn=Math.min(mn,x)}ok(mx>590&&mn<75,"va y vuelve "+mn+" "+mx)}
{ // Desvío de punta: por donde diga; de talón, se pone solo.
 const ps=monta("fleischmann",[["9100"],["9171"],["9100"],{de:[1,2]},["9100"]]);
 for(const pos of[0,1]){const m=crea(ps);ok(m.posiciones(1)===2,"el desvío tiene dos posiciones");ok(m.posiciones(0)===1,"la recta, una");m.mueve(1,pos);ok(m.posicion(1)===pos,"posición puesta");const t=m.pon({largos:[100],pieza:0,ruta:0,s:150,sentido:1});t.pide=200;anda(m,12);const c=m.coches(t)[0];ok(pos?c.y>20:Math.abs(c.y)<.1,"sale por donde dice "+pos+" y="+c.y);
  const r=m.crea||0;m.mueve(1,1-pos);ok(m.posicion(1)===1-pos,"libre, se mueve");m.invierte(t);t.pide=200;anda(m,12);ok(m.posicion(1)===pos,"de talón lo pone el tren");ok(m.coches(t)[0].x<80,"pasa el talón")}
 const m=crea(ps),t=m.pon({largos:[100],pieza:1,ruta:0,s:80,sentido:1});ok(!m.mueve(1,1)&&m.posicion(1)===0,"con el tren encima no se mueve");ok(m.ocupada(1)&&m.ocupada(0)&&!m.ocupada(2),"piezas ocupadas")}
{ // Triple.
 const m=crea(monta("fleischmann",[["9100"],["9157"]]));ok(m.posiciones(1)===3,"triple: tres posiciones");m.mueve(1,2);const t=m.pon({largos:[60],pieza:0,ruta:0,s:100,sentido:1});t.pide=100;anda(m,8);ok(m.coches(t)[0].y>2,"triple a la derecha")}
{ // Cruce sencillo: sigue recto. Cruce de unión: según la posición.
 const m=crea(monta("fleischmann",[["9100"],["9163"],["9100"]]));ok(m.posiciones(1)===1,"el cruce no se mueve");const t=m.pon({largos:[100],pieza:0,ruta:0,s:150,sentido:1});t.pide=200;anda(m,8);cerca(m.coches(t)[0].y,0,"cruza recto")
 ;for(const pos of[0,1]){const k=crea(monta("fleischmann",[["9100"],["9185"],["9100"],{de:[1,3]},["9100"]]));ok(k.posiciones(1)===2,"el de unión tiene dos");k.mueve(1,pos);const u=k.pon({largos:[100],pieza:0,ruta:0,s:150,sentido:1});u.pide=200;anda(k,10);const y=k.coches(u)[0].y;ok(pos?y>20:Math.abs(y)<.1,"unión "+pos+" y="+y)}}
{ // Dos trenes: el de atrás para sin tocar, y sigue cuando se aparta.
 const m=crea(monta("fleischmann",oval)),a=m.pon({largos:[100,120],pieza:1,ruta:0,s:221,sentido:1}),b=m.pon({largos:[100],pieza:0,ruta:0,s:110,sentido:1});ok(a&&b,"caben los dos");b.pide=200;anda(m,5);ok(b.v===0&&b.motivo==="tren","para detrás: "+b.motivo);
 const A=m.coches(a)[1],B=m.coches(b)[0];ok(A.x-60-(B.x+50)>0,"no toca");ok(A.x-60-(B.x+50)<60,"se acerca");a.pide=200;anda(m,3);ok(b.v>0&&!b.motivo,"sigue solo");
 ok(!m.pon({largos:[100],pieza:m.lugar(a).pieza,ruta:0,s:m.lugar(a).s,sentido:1}),"no se pone encima de otro");m.quita(a);ok(m.trenes.length===1&&!m.trenes.includes(a),"se quita")}
{ // Vías paralelas a 33,6 mm: no se estorban. A distinta altura, tampoco.
 const p=monta("fleischmann",[["9100"],["9100"],["9100"]]),q=p.map(k=>({...k,p:[k.p[0],33.6,0]}));let m=crea([...p,...q]),a=m.pon({largos:[100,120],pieza:0,ruta:0,s:221,sentido:1}),b=m.pon({largos:[100,120],pieza:5,ruta:0,s:1,sentido:-1});ok(a&&b,"paralelas: caben");a.pide=b.pide=150;anda(m,8);ok(a.motivo==="fin"&&b.motivo==="fin","paralelas: llegan al final "+a.motivo+" "+b.motivo);
 const c=monta("fleischmann",[["9100"],["9100"]]).map(k=>({...k,p:T.componer([222,-222,90],k.p),z:[50,50]}));m=crea([...p,...c]);a=m.pon({largos:[100],pieza:0,ruta:0,s:101,sentido:1});b=m.pon({largos:[100,100,100],pieza:4,ruta:0,s:100,sentido:1});ok(a&&b,"puente: caben");a.pide=150;anda(m,8);ok(a.motivo==="fin","pasa por debajo "+a.motivo);cerca(m.coches(b)[0].z,50,"altura del de arriba")}
{ // Altura en la cuesta.
 const m=crea(monta("fleischmann",[["9100"],["9100"]],0,3)),t=m.pon({largos:[100],pieza:1,ruta:0,s:161,sentido:1});cerca(m.coches(t)[0].z,(222+111)*.03,"altura en la cuesta",.05)}
{ // Un tren más largo que el circuito, o que no cabe en la vía: no se pone.
 const m=crea(monta("fleischmann",[["9100"]]));ok(m.pon({largos:[100,150],pieza:0,ruta:0,s:221,sentido:1})===null,"no cabe");const o=crea(monta("fleischmann",Array(8).fill(["9120"])));ok(o.pon({largos:Array(12).fill(120),pieza:0,ruta:0,s:50,sentido:1})===null,"más largo que el círculo");ok(o.trenes.length===0,"no queda ninguno");
 const c=crea(monta("fleischmann",[["9100"]])).pon({largos:[100],pieza:0,ruta:0,s:20,sentido:1});ok(c,"cabe si se corre un poco: pon ajusta el sitio")}
{ // Placa giratoria: solo se pasa si el puente está enfrente; con la máquina encima, gira con ella.
 const m=crea(monta("fleischmann",[["9100"],["9152"],["9100"]].slice(0,2)));ok(m.posiciones(1)===24,"puente: 24 posiciones");m.mueve(1,3);const t=m.pon({largos:[80],pieza:0,ruta:0,s:100,sentido:1});t.pide=150;anda(m,5);ok(t.motivo==="puente"&&t.v===0,"espera al puente: "+t.motivo);m.mueve(1,0);anda(m,1);ok(t.v>0,"entra");
 for(let i=0;i<400&&m.lugar(t).pieza===1&&m.lugar(t).s<165||m.lugar(t).pieza!==1;i++)m.avanza(.02);t.pide=0;t.v=0;const c=m.coches(t)[0];ok(m.mueve(1,6),"gira con la máquina encima");const d=m.coches(t)[0];cerca(Math.abs(T.gira(d.a-c.a)),45,"ha girado 45°",.2);cerca(Math.hypot(d.x-222-126,d.y),Math.hypot(c.x-222-126,c.y),"sobre el centro",.5)}
{ // Tramos entre desvíos: lo que mide cada apartadero.
 const ps=monta("fleischmann",[["9100"],["9171"],["9100"],["9101"],{de:[1,2]},["9100"]]),t=crea(ps).tramos();cerca(t.length,3,"tres tramos",0);const L=t.map(x=>Math.round(x.largo)).sort((a,b)=>a-b);ok(L.join()==="222,222,333","largos "+L);ok(t.every(x=>x.piezas.length&&!x.piezas.includes(1)),"sin el desvío");ok(crea(monta("fleischmann",oval)).tramos().length===1,"óvalo: un tramo");cerca(crea(monta("fleischmann",oval)).tramos()[0].largo,Lov,"largo del óvalo",1)}
{ // Al azar en todos los sistemas: óvalos con desvíos, varios trenes, órdenes sueltas. Nunca se solapan ni se salen.
 let r=7;const az=k=>(r=(r*48271)%2147483647)%k;for(let v=0;v<40;v++){const o=[["9100"],["9171"],["9100"],...Array(4).fill(["9120"]),["9100"],["9101"],["9100"],...Array(4).fill(["9120"]),{de:[1,2]},["9100"],["9101"]],m=crea(monta("fleischmann",o)),l=[];for(let i=0;i<3;i++){const t=m.pon({largos:Array(1+az(3)).fill(0).map(()=>60+az(100)),pieza:[0,7,10,13][az(4)],ruta:0,s:az(110),sentido:az(2)?1:-1});if(t){t.pide=50+az(300);t.vuelve=!!az(2);l.push(t)}}
  for(let i=0;i<900;i++){m.avanza(.016+az(80)/1000);if(!az(40))m.mueve(1,az(2));if(!az(90)&&l.length)m.invierte(l[az(l.length)]);if(i%9)continue;const c=l.map(t=>m.coches(t));sano(m,"azar");for(let a=0;a<l.length;a++)for(let b=a+1;b<l.length;b++)for(const p of c[a])for(const q of c[b])ok(Math.hypot(p.x-q.x,p.y-q.y)>16,`azar ${v}: se tocan ${Math.hypot(p.x-q.x,p.y-q.y).toFixed(1)}`)}}}
console.log(mal?`${mal} fallos de ${n}`:`Todo bien: ${n}`);process.exit(mal?1:0);
