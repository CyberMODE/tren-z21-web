// node test/probar_proponer.js [proponer.js]   propuestas de circuitos: cada una se vuelve a montar y se comprueba pieza a pieza
"use strict";
const T=require("../web/trazado.js"),V=require("../web/vias.js"),P=require(require("path").resolve((require.main===module&&process.argv[2])||__dirname+"/../web/proponer.js"));
let mal=0,n=0;const di=(q,v,x="")=>{n++;if(!v){mal++;console.log("MAL  "+q,x)}};
const S=id=>V.find(s=>s.id===id);
// Lo que tiene que cumplir cualquier propuesta. Devuelve la lista de fallos.
function valida(s,inv,tab,p){const f=[],por=Object.fromEntries(s.piezas.map(q=>[q.r,q])),cu={},margen=10;
 for(const q of p.piezas){if(!por[q.r])return["pieza desconocida "+q.r];cu[q.r]=(cu[q.r]||0)+1;if(![q.x,q.y,q.a].every(Number.isFinite))f.push("números")}
 for(const r in cu)if(cu[r]>(inv[r]||0))f.push(`usa ${cu[r]} de ${r} y hay ${inv[r]||0}`);
 const l=p.piezas.map(q=>({p:[q.x,q.y,q.a],f:T.forma(por[q.r],{espejo:!!q.e}),z:0,s:por[q.r]})),u=T.uniones(l,{mm:1.05,grados:1.05});
 if(T.grupo(l.length,u.uniones,0).size!==l.length)f.push("no está todo unido");
 // Sin topera, un final de vía suelto solo vale si la propuesta lo dice.
 if(u.libres.length!==p.libres)f.push(`dice ${p.libres} extremos y hay ${u.libres.length}`);
 const tr=l.flatMap((q,i)=>q.f.rutas.map(r=>({i,pts:r.pts.flatMap((c,k,a)=>{if(!k)return[];const b=a[k-1],m=Math.max(1,Math.ceil(Math.hypot(c[0]-b[0],c[1]-b[1])/6));return Array.from({length:m+1},(_,j)=>T.componer(q.p,[b[0]+(c[0]-b[0])*j/m,b[1]+(c[1]-b[1])*j/m,0]))})})));
 const w=s.ancho/2+margen-.5;if(tr.some(t=>t.pts.some(c=>c[0]<w||c[1]<w||c[0]>tab.ancho-w||c[1]>tab.alto-w)))f.push("se sale");
 // Vías que no se tocan: 25 mm entre ejes como poco. Entre piezas unidas (o con una de por medio) no se mira: salen del mismo sitio, pero no pueden pisarse (los ramales de un desvío arrancan a 13 mm).
 const ve=l.map(()=>new Set());for(const[a,,b]of u.uniones){ve[a].add(b);ve[b].add(a)}
 const cerca=(a,b)=>{if(a===b)return true;let c=new Set([a]);for(let k=0;k<3;k++){for(const x of[...c])for(const y of ve[x])c.add(y);if(c.has(b))return true}return false};
 for(let i=0;i<tr.length;i++)for(let j=i+1;j<tr.length;j++){const A=tr[i].i,B=tr[j].i;if(A===B||ve[A].has(B))continue;const m=cerca(A,B)?12.4:25;if(tr[i].pts.some(a=>tr[j].pts.some(b=>Math.hypot(a[0]-b[0],a[1]-b[1])<m))){f.push("vías demasiado juntas: "+p.piezas[tr[i].i].r+" y "+p.piezas[tr[j].i].r);i=1e9;break}}
 // Piezas vecinas: tampoco pueden doblarse sobre sí mismas ni estar puestas una encima de otra.
 for(let i=0;i<l.length;i++)for(let j=i+1;j<l.length;j++){const a=tr.filter(t=>t.i===i).flatMap(t=>t.pts),b=tr.filter(t=>t.i===j).flatMap(t=>t.pts);if(a.filter(c=>b.some(d=>Math.hypot(c[0]-d[0],c[1]-d[1])<4)).length>a.length*.4)f.push("una pieza encima de otra")}
 const L=l.reduce((t,q)=>t+q.f.rutas.reduce((x,r)=>x+r.largo,0),0);if(Math.abs(L-p.largo)>1)f.push(`largo ${p.largo} ≠ ${L}`);
 if(p.desvios!==p.piezas.filter(q=>por[q.r].t==="d").length)f.push("cuenta de desvíos");
 return f}
const firma=p=>{const c={};for(const q of p.piezas)c[q.r]=(c[q.r]||0)+1;return p.tipo+JSON.stringify(Object.entries(c).sort())+Math.round(p.largo)};
function prueba(q,id,inv,tab,op={},pide={}){const s=S(id),t=Date.now(),r=P.proponer(s,inv,tab,{ms:1200,semilla:1,...op}),ms=Date.now()-t;
 di(q+" tiempo",ms<2200,ms);di(q+" formato",r&&Array.isArray(r.propuestas)&&r.propuestas.length<=(op.max||6));
 for(const[i,p]of r.propuestas.entries()){const f=valida(s,inv,tab,p);di(`${q} ${i} (${p.tipo})`,!f.length,f.slice(0,4).join("; "))}
 di(q+" sin repetir",new Set(r.propuestas.map(firma)).size===r.propuestas.length);
 if(pide.min)di(q+" cuántas",r.propuestas.length>=pide.min,r.propuestas.length);
 for(const t of pide.tipos||[])di(q+" trae "+t,r.propuestas.some(p=>p.tipo===t),r.propuestas.map(p=>p.tipo).join());
 if(pide.desvios)di(q+" usa los desvíos",r.propuestas.some(p=>p.desvios>=pide.desvios),r.propuestas.map(p=>p.desvios).join());
 console.log(`${q}: ${ms} ms · `+r.propuestas.map(p=>`${p.tipo} ${p.piezas.length}p ${(p.largo/1000).toFixed(2)}m ${p.desvios}d ${p.libres}l`).join(" | ")+(r.falta?" · falta "+JSON.stringify(r.falta):""));return r}
if(require.main===module){
const F="fleischmann";
let r=prueba("caja de inicio",F,{"9120":8,"9100":2},{ancho:1000,alto:600},{},{min:1,tipos:["ovalo"]});di("óvalo entero",r.propuestas[0]?.piezas.length===10&&r.propuestas[0].libres===0);
prueba("solo el círculo",F,{"9120":8},{ancho:420,alto:420},{},{min:1});
prueba("mitades distintas",F,{"9120":8,"9100":1,"9101":2},{ancho:1000,alto:600},{},{min:1,tipos:["ovalo"]});
prueba("vertical",F,{"9120":8,"9100":4},{ancho:500,alto:1200},{},{min:1});
prueba("con apartadero",F,{"9120":8,"9100":6,"9101":6,"9170":1,"9171":1,"9136":2},{ancho:1400,alto:600},{},{min:2,tipos:["apartadero"],desvios:2});
prueba("vía muerta",F,{"9120":8,"9100":4,"9101":4,"9170":1,"9136":1,"9116":1},{ancho:1200,alto:600},{},{min:2,tipos:["muerta"],desvios:1});
prueba("dos óvalos",F,{"9120":8,"9125":8,"9100":8,"9101":10,"9170":2,"9171":2},{ancho:1200,alto:600},{},{min:2,tipos:["doble"]});
prueba("grande",F,{"9100":30,"9101":20,"9102":4,"9103":10,"9104":10,"9120":12,"9122":12,"9125":12,"9127":12,"9130":6,"9131":6,"9135":4,"9136":12,"9170":4,"9171":4,"9178":2,"9179":2,"9157":1,"9116":6},{ancho:1700,alto:750},{},{min:5,desvios:2});
prueba("kato",'kato',{"20-000":8,"20-010":4,"20-020":4,"20-040":4,"20-100":8,"20-120":8,"20-220":2,"20-221":2,"S60L":2,"S60R":2,"20-160":4,"20-063":2},{ancho:1500,alto:800},{},{min:3,desvios:1});
prueba("peco",'peco-setrack',{"ST-1":16,"ST-11":8,"ST-2":4,"ST-3":4,"ST-12":6,"ST-15":8,"ST-5":2,"ST-6":2,"ST-14":4},{ancho:1200,alto:700},{},{min:3,desvios:1});
prueba("ocho",'kato',{"20-320":1,"20-100":12,"20-000":4,"20-010":8,"20-020":6,"20-040":4,"20-030":2},{ancho:1600,alto:900},{},{min:1,tipos:["ocho"]});
r=prueba("faltan curvas",F,{"9120":5,"9100":4},{ancho:1200,alto:600});di("dice qué falta",r.falta?.motivo==="curvas"&&r.falta.r==="9120"&&r.falta.n===3,JSON.stringify(r.falta));di("sin circuito cerrado",r.propuestas.every(p=>p.tipo==="linea"));
r=prueba("no cabe",F,{"9120":8,"9100":4},{ancho:380,alto:380});di("dice cuánto hace falta",!r.propuestas.length&&r.falta?.motivo==="espacio"&&Math.abs(r.falta.ancho-420)<=1&&Math.abs(r.falta.alto-420)<=1,JSON.stringify(r.falta));
r=prueba("nada",F,{},{ancho:1000,alto:600});di("nada: motivo",!r.propuestas.length&&r.falta?.motivo==="vacio");
prueba("maniobras",F,{"9100":4,"9101":4,"9170":1,"9171":1,"9136":2,"9116":3},{ancho:1400,alto:400},{},{min:1,tipos:["linea"],desvios:1});
prueba("solo flexible y rarezas",F,{"9106":3,"9152":1,"9161":1,"9110":2},{ancho:1000,alto:600});
prueba("max",F,{"9120":8,"9100":6,"9101":6,"9170":1,"9171":1,"9136":2},{ancho:1400,alto:600},{max:2});
const a=P.proponer(S(F),{"9120":8,"9122":12,"9100":6,"9101":8},{ancho:1700,alto:900},{ms:1200,semilla:1}),b=P.proponer(S(F),{"9120":8,"9122":12,"9100":6,"9101":8},{ancho:1700,alto:900},{ms:1200,semilla:77});di("otra semilla, otras formas",JSON.stringify(a.propuestas)!==JSON.stringify(b.propuestas));
di("formas sinuosas",[...a.propuestas,...b.propuestas].some(p=>p.tipo==="sinuoso"),[...a.propuestas,...b.propuestas].map(p=>p.tipo).join());
console.log(mal?mal+" fallos de "+n:"Todo bien: "+n);process.exit(mal?1:0)}
module.exports={valida};
