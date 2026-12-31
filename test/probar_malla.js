// La malla 3D de las vías (web/malla.js):  node test/probar_malla.js
"use strict";
const T=require("../web/trazado.js"),V=require("../web/vias.js"),M=require("../web/malla.js"),P=require("../web/proponer.js"),N=require("../web/niveles.js");
let n=0,mal=0;const ok=(c,t)=>{n++;if(!c){mal++;if(mal<25)console.log("MAL",t)}},cerca=(a,b,e=.01)=>Math.abs(a-b)<=e;
const VIAS=V.VIAS||V;
const pieza=(s,q,p=[0,0,0],z=0,o={})=>{const f=T.forma(q,o);return{t:q.t,p,f,z:Array.isArray(z)?z:f.puertos.map(()=>z),w:s.ancho,R:q.R,foso:q.foso}};
function sana(m,t){
  ok(m.pos.length===m.nor.length&&m.pos.length%3===0&&m.idx.length%3===0,t+" tamaños");
  ok(m.pos.every(Number.isFinite)&&m.nor.every(Number.isFinite),t+" números");
  ok(m.idx.every(i=>i<m.pos.length/3),t+" índices");
  let malos=0;for(let i=0;i<m.nor.length;i+=3)if(!cerca(Math.hypot(m.nor[i],m.nor[i+1],m.nor[i+2]),1,1e-3))malos++;ok(!malos,t+" normales");
  // el lado de cada cara: el producto vectorial va hacia donde la normal
  malos=0;const v=i=>[m.pos[3*i],m.pos[3*i+1],m.pos[3*i+2]];
  for(let k=0;k<m.idx.length;k+=3){const[a,b,c]=[v(m.idx[k]),v(m.idx[k+1]),v(m.idx[k+2])],u=b.map((x,i)=>x-a[i]),w=c.map((x,i)=>x-a[i]);
    const g=[u[1]*w[2]-u[2]*w[1],u[2]*w[0]-u[0]*w[2],u[0]*w[1]-u[1]*w[0]],l=Math.hypot(...g),i=3*m.idx[k];if(l>1e-3&&(g[0]*m.nor[i]+g[1]*m.nor[i+1]+g[2]*m.nor[i+2])/l<.5)malos++}
  ok(!malos,t+" caras del revés: "+malos)}
const caja=m=>{const o=[1/0,1/0,1/0,-1/0,-1/0,-1/0];for(let i=0;i<m.pos.length;i++){const k=i%3;o[k]=Math.min(o[k],m.pos[i]);o[k+3]=Math.max(o[k+3],m.pos[i])}return o};
const S=VIAS[0],recta=S.piezas.find(q=>q.t==="r"),L=recta.L,w=S.ancho;
{ // una recta, plana
  const r=M.crea([pieza(S,recta,[100,50,0])]),b=caja(r.balasto),c=caja(r.carriles);
  ok(cerca(b[0],100)&&cerca(b[3],100+L)&&cerca(b[2],50-w/2)&&cerca(b[5],50+w/2)&&cerca(b[1],0)&&cerca(b[4],3),"caja del balasto "+b);
  ok(cerca(c[1],3.8)&&cerca(c[4],5.8)&&cerca(c[2],50-5.3)&&cerca(c[5],50+5.3),"caja de los carriles "+c);
  ok(r.losa.idx.length===0,"en el suelo no hay losa");
  ok(r.traviesas.length===Math.round(L/6),"traviesas "+r.traviesas.length);const t=r.traviesas[0];ok(t.length===5&&cerca(t[0],100+L/r.traviesas.length/2)&&cerca(t[1],3.4)&&cerca(t[2],50)&&cerca(t[3],0)&&cerca(t[4],0),"primera traviesa "+t)}
{ // en alto y en cuesta
  const r=M.crea([pieza(S,recta,[0,0,90],[50,50+L*.03])]),c=caja(r.carriles),l=caja(r.losa),t=r.traviesas[0];
  ok(cerca(c[1],53.8)&&cerca(c[4],55.8+L*.03)&&cerca(c[2],0)&&cerca(c[5],L),"carriles en cuesta "+c);
  ok(cerca(l[1],44)&&cerca(l[4],50+L*.03)&&cerca(l[3]-l[0],w+4),"losa "+l);ok(cerca(t[3],Math.PI/2)&&cerca(t[4],Math.atan(.03),1e-3),"inclinación "+t);
  const bajo=M.crea([pieza(S,recta,[0,0,0],[0,4])]);ok(caja(bajo.losa)[1]>=-1e-6,"la losa no atraviesa el tablero")}
for(const s of VIAS)for(const q of s.piezas)for(const espejo of[false,true]){ // todo el catálogo, girado y en alto
  const z=q.t==="r"||q.t==="c"?[30,34]:30,op={espejo,fin:[200,30,12]},p=pieza(s,q,[10,20,37],z,op),r=M.crea([p]),t=s.id+" "+q.r;
  for(const k of["balasto","carriles","losa"])sana(r[k],t+" "+k);
  ok(r.traviesas.length>0&&r.traviesas.flat().every(Number.isFinite),t+" traviesas");
  // en cada puerto, el corte de los carriles queda a escuadra con la vía
  p.f.puertos.forEach((q0,i)=>{const g=T.componer(p.p,q0),a=g[2]*Math.PI/180;for(const l of[-5.3,5.3]){const x=g[0]-Math.sin(a)*l,y=g[1]+Math.cos(a)*l,h=p.z[i]+5.8;let d=1/0;const o=r.carriles.pos;for(let k=0;k<o.length;k+=3)d=Math.min(d,Math.hypot(o[k]-x,o[k+1]-h,o[k+2]-y));ok(d<.05,t+" puerto "+i+" a "+d.toFixed(3))}});
  if(q.t==="p"){let den=0;const c=T.componer(p.p,[q.R,0,0]);for(let k=0;k<r.carriles.pos.length;k+=3)if(Math.hypot(r.carriles.pos[k]-c[0],r.carriles.pos[k+2]-c[1])<q.foso-.6)den++;ok(!den,t+" carriles dentro del foso")}}
{ // las traviesas de un desvío no se pisan
  const q=S.piezas.find(q=>q.t==="d"),t=M.crea([pieza(S,q)]).traviesas;let d=1/0;for(let i=0;i<t.length;i++)for(let j=0;j<i;j++)d=Math.min(d,Math.hypot(t[i][0]-t[j][0],t[i][2]-t[j][2]));ok(d>=3.99,"traviesas a "+d)}
function dist(p,a,b){const x=b[0]-a[0],y=b[1]-a[1],t=Math.max(0,Math.min(1,((p[0]-a[0])*x+(p[1]-a[1])*y)/(x*x+y*y||1)));return Math.hypot(a[0]+x*t-p[0],a[1]+y*t-p[1])}
function pilaresBien(ps,t){const l=M.pilares(ps);
  for(const q of l){ok([q.x,q.y,q.alto,q.a].every(Number.isFinite)&&q.alto>=9,t+" pilar "+JSON.stringify(q));
    for(const p of ps)for(const r of p.f.rutas){const g=r.pts.map(u=>T.componer(p.p,[...u,0]));for(let k=1;k<g.length;k++)if(Math.min(...p.z)<q.alto-6&&dist([q.x,q.y],g[k-1],g[k])<p.w/2+12-.5)ok(false,t+" pilar encima de una vía")}}
  return l}
{ok(M.pilares([pieza(S,recta)]).length===0,"en el suelo no hay pilares");
  const alto=pieza(S,recta,[0,0,0],60),l=pilaresBien([alto],"uno");ok(l.length>=1&&cerca(l[0].alto,54)&&cerca(l[0].y,0),"pilar solo "+JSON.stringify(l));
  // una vía cruza por debajo, justo en medio: el pilar se aparta
  const b=pieza(S,recta,[L/2,-L/2,90]),m=pilaresBien([alto,b],"cruce");ok(m.length>=1,"con otra debajo, se aparta")
  const fila=Array.from({length:8},(_,i)=>pieza(S,recta,[i*L,0,0],60)),k=pilaresBien(fila,"fila").map(q=>q.x).sort((a,b)=>a-b);let h=k[0];for(let i=1;i<k.length;i++)h=Math.max(h,k[i]-k[i-1]);ok(h<=330&&k.length<=8*L/100,"pilares repartidos: "+k)}
let con=0;for(const [nombre,G] of[["planta",P],["niveles",N]])for(let semilla=1;semilla<4;semilla++){ // circuitos enteros
  const inv=Object.fromEntries(S.piezas.filter(q=>"rcd".includes(q.t)).map(q=>[q.r,12])),o=G.proponer(S,inv,{ancho:1600,alto:900},{ms:900,semilla}),lista=Array.isArray(o)?o:o.propuestas||o.lista||[];
  for(const c of lista){con++;const ps=c.piezas.map(q=>{const e=S.piezas.find(x=>x.r===q.r),f=T.forma(e,{espejo:!!q.e});return{t:e.t,p:[q.x,q.y,q.a],f,w,z:f.puertos.map((_,i)=>i&&!"dxp".includes(e.t)?q.z+f.rutas[0].largo*q.pe/100:q.z)}});
    const r=M.crea(ps);for(const k of["balasto","carriles","losa"])sana(r[k],nombre+" "+k);pilaresBien(ps,nombre)}}
ok(con>5,"circuitos propuestos: "+con);
{const r=M.crea([]);ok(r.balasto.pos.length===0&&r.traviesas.length===0&&M.pilares([]).length===0,"dibujo vacío")}
console.log(mal?`${mal} de ${n} mal`:`Bien: ${n} comprobaciones, ${con} circuitos`);process.exit(mal?1:0);
