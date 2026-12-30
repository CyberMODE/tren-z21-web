// node test/probar_niveles.js [niveles.js]   circuitos en dos alturas: se vuelven a montar y se mira que quepa el tren por debajo
"use strict";
const T=require("../web/trazado.js"),V=require("../web/vias.js"),P=require(require("path").resolve((require.main===module&&process.argv[2])||__dirname+"/../web/niveles.js"));
let mal=0,n=0;const di=(q,v,x="")=>{n++;if(!v){mal++;console.log("MAL  "+q,x)}};
const S=id=>V.find(s=>s.id===id),MARGEN=10,PASO=50,CUESTA=3.5;
function valida(s,inv,tab,p,{cuesta=CUESTA,paso=PASO}={}){const f=[],por=Object.fromEntries(s.piezas.map(q=>[q.r,q])),cu={};
 for(const q of p.piezas){if(!por[q.r])return["pieza desconocida "+q.r];cu[q.r]=(cu[q.r]||0)+1;if(![q.x,q.y,q.a,q.z,q.pe].every(Number.isFinite))return["números"];if(Math.abs(q.pe)>cuesta+.01)f.push("cuesta "+q.pe);if("dx".includes(por[q.r].t)&&q.pe)f.push(q.r+" en cuesta")}
 for(const r in cu)if(cu[r]>(inv[r]||0))f.push(`usa ${cu[r]} de ${r} y hay ${inv[r]||0}`);
 const l=p.piezas.map(q=>{const g=T.forma(por[q.r],{espejo:!!q.e}),z=k=>k&&!"dx".includes(por[q.r].t)?q.z+g.rutas[0].largo*q.pe/100:q.z;return{p:[q.x,q.y,q.a],f:g,z:g.puertos.map((_,k)=>z(k)),q}}),u=T.uniones(l,{mm:1.05,grados:1.05,dz:1});
 if(T.grupo(l.length,u.uniones,0).size!==l.length)f.push("no está todo unido");
 if(u.libres.length!==p.libres)f.push(`dice ${p.libres} extremos y hay ${u.libres.length}`);
 const pts=l.map(q=>q.f.rutas.flatMap(r=>{let s=0;const o=[];r.pts.forEach((c,k,a)=>{if(!k)return;const b=a[k-1],d=Math.hypot(c[0]-b[0],c[1]-b[1]),m=Math.max(1,Math.ceil(d/6));for(let j=0;j<=m;j++){const w=T.componer(q.p,[b[0]+(c[0]-b[0])*j/m,b[1]+(c[1]-b[1])*j/m,0]);o.push([w[0],w[1],q.q.z+(s+d*j/m)*q.q.pe/100])}s+=d});return o}));
 const w=s.ancho/2+MARGEN-.5;if(pts.some(t=>t.some(c=>c[0]<w||c[1]<w||c[0]>tab.ancho-w||c[1]>tab.alto-w)))f.push("se sale");
 if(pts.some(t=>t.some(c=>c[2]<-.5)))f.push("por debajo del tablero");
 const ve=l.map(()=>new Set());for(const[a,,b]of u.uniones){ve[a].add(b);ve[b].add(a)}
 let cruces=0;for(let i=0;i<l.length&&f.length<4;i++){let c=new Set([i]);for(let k=0;k<3;k++)for(const x of[...c])for(const y of ve[x])c.add(y);
  for(let j=i+1;j<l.length;j++){if(ve[i].has(j))continue;const m=c.has(j)?12.4:25;let toca=false,junto=false;for(const a of pts[i])for(const b of pts[j]){if(Math.abs(a[0]-b[0])>25||Math.abs(a[1]-b[1])>25||Math.hypot(a[0]-b[0],a[1]-b[1])>=m)continue;Math.abs(a[2]-b[2])<paso-.5?toca=true:junto=true}
   if(toca)f.push(`${p.piezas[i].r} y ${p.piezas[j].r} chocan`);else if(junto&&m===25)cruces++}}
 const L=l.reduce((t,q)=>t+q.f.rutas.reduce((x,r)=>x+r.largo,0),0);if(Math.abs(L-p.largo)>1)f.push(`largo ${p.largo} ≠ ${L}`);
 if(p.desvios!==p.piezas.filter(q=>por[q.r].t==="d").length)f.push("cuenta de desvíos");
 const alto=Math.max(...pts.flat().map(c=>c[2]));if(Math.abs(alto-p.altura)>1)f.push(`altura ${p.altura} ≠ ${alto}`);
 if(!cruces)f.push("ninguna vía pasa por encima de otra");if(alto<paso)f.push("no sube");
 return f}
const firma=p=>{const c={};for(const q of p.piezas)c[q.r]=(c[q.r]||0)+1;return p.tipo+JSON.stringify(Object.entries(c).sort())+Math.round(p.largo)};
function prueba(q,id,inv,tab,op={},pide={}){const s=S(id),t=Date.now(),r=P.proponer(s,inv,tab,{ms:1500,semilla:1,...op}),ms=Date.now()-t;
 di(q+" tiempo",ms<2600,ms);for(const[i,p]of r.propuestas.entries()){const f=valida(s,inv,tab,p,op);di(`${q} ${i} (${p.tipo})`,!f.length,f.slice(0,4).join("; "))}
 di(q+" sin repetir",new Set(r.propuestas.map(firma)).size===r.propuestas.length);if(pide.min)di(q+" cuántas",r.propuestas.length>=pide.min,r.propuestas.length);
 for(const t of pide.tipos||[])di(q+" trae "+t,r.propuestas.some(p=>p.tipo===t),r.propuestas.map(p=>p.tipo).join());
 console.log(`${q}: ${ms} ms · `+r.propuestas.map(p=>`${p.tipo} ${p.piezas.length}p ${(p.largo/1000).toFixed(2)}m ${p.desvios}d ${p.libres}l ${Math.round(p.altura)}mm ${Math.max(...p.piezas.map(q=>Math.abs(q.pe))).toFixed(1)}%`).join(" | ")+(r.falta?" · falta "+JSON.stringify(r.falta):""));return r}
if(require.main===module){
const F="fleischmann",mucho=(id,k=60)=>Object.fromEntries(S(id).piezas.filter(p=>"rcdxb".includes(p.t)).map(p=>[p.r,k]));
prueba("pasa por encima",F,{"9120":16,"9100":14,"9101":10,"9103":6,"9104":6,"9122":6},{ancho:1700,alto:900},{},{min:2,tipos:["puente"]});
prueba("dos pisos",F,{"9120":18,"9125":10,"9100":16,"9101":30,"9102":8,"9103":10,"9104":10,"9170":2,"9171":2},{ancho:1700,alto:750},{},{min:1,tipos:["pisos"]});
prueba("sin límite",F,mucho(F),{ancho:1700,alto:750},{},{min:3,tipos:["puente","pisos"]});
prueba("sin límite, kato","kato",mucho("kato"),{ancho:1800,alto:900},{},{min:2,tipos:["puente"]});
prueba("sin límite, peco","peco-setrack",mucho("peco-setrack"),{ancho:1800,alto:900},{},{min:2,tipos:["puente"]});
prueba("cuesta suave",F,mucho(F),{ancho:2400,alto:1000},{cuesta:2.5},{min:1});
let r=prueba("no cabe",F,mucho(F),{ancho:600,alto:450});di("no cabe: motivo",r.propuestas.length>0||r.falta?.motivo==="espacio",JSON.stringify(r.falta));
r=prueba("pocas piezas",F,{"9120":8,"9100":2},{ancho:1700,alto:900});di("pocas: motivo",!r.propuestas.length&&r.falta?.motivo==="piezas",JSON.stringify(r.falta));
r=prueba("nada",F,{},{ancho:1700,alto:900});di("nada",!r.propuestas.length&&!!r.falta);
console.log(mal?mal+" fallos de "+n:"Todo bien: "+n);process.exit(mal?1:0)}
module.exports={valida};
