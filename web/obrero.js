"use strict";
// Busca circuitos en segundo plano, para que la página no se quede parada mientras tanto.
if(typeof importScripts==="function")importScripts("/vias.js","/trazado.js","/proponer.js","/niveles.js");
const Obrero=(()=>{
 const uno=typeof Proponer!=="undefined"?Proponer:require("./proponer.js"),dos=typeof Niveles!=="undefined"?Niveles:require("./niveles.js"),V=typeof VIAS!=="undefined"?VIAS:require("./vias.js");
 // Lo que se puede comprar en cada tanda, de un circuito pequeño a uno grande: curvas, rectas, desvíos, cruces y toperas de cada referencia.
 const TANDAS={1:[[8,4,0,0,0],[8,8,2,0,2],[16,12,2,1,2],[24,30,6,1,6]],2:[[16,20,0,0,0],[24,40,2,0,2],[40,60,6,1,4]]};
 // Lo que ya se tiene y, además, piezas corrientes: sin nombre propio y sin motor, salvo que el sistema no tenga otras.
 // De curvas, dos radios vecinos (cambian con cada búsqueda) y las que enderezan los desvíos: así la lista de la compra sale corta.
 function tienda(s,inv,[c,r,d,x,b],vez,ancho,alto){const o={...inv},n={c,r,d,x,b},buenas=t=>{const l=s.piezas.filter(p=>p.t===t);return[p=>!p.n&&!p.m,p=>!p.m,()=>true].map(f=>l.filter(f)).find(l=>l.length)||[]};
  const ds=buenas("d"),angulos=new Set(ds.flatMap(p=>p.ramas.slice(1).map(q=>Math.abs(q[2])))),cs=buenas("c"),cabe=Math.min(ancho,alto)/2-s.ancho/2-10;
  // Un radio sirve si con él se cierra la media vuelta y entra en el tablero.
  const radios=[...new Set(cs.filter(p=>180%p.A===0&&p.R<=cabe).map(p=>p.R))].sort((a,b)=>a-b),k=radios.length>1?vez%(radios.length-1):0,dos=new Set(radios.slice(k,k+2));
  for(const t in n){let l=buenas(t);if(t==="c"){if(dos.size)l=l.filter(p=>dos.has(p.R));const e=[...angulos].map(a=>cs.find(p=>Math.abs(p.A-a)<.01)).filter(p=>p&&!l.includes(p));for(const p of e)o[p.r]=(o[p.r]||0)+n.d*2}
   for(const p of l)o[p.r]=(o[p.r]||0)+n[t]}
  return o}
 const cuenta=p=>{const c={};for(const q of p.piezas)c[q.r]=(c[q.r]||0)+1;return c};
 const compra=(c,inv)=>Object.entries(c).reduce((s,[r,n])=>s+Math.max(0,n-(inv[r]||0)),0);
 function busca({sis,inv,ancho,alto,plantas=1,comprar=false,semilla=1,ms=1500,max=8,vistas:ya=[]}){
  const s=V.find(s=>s.id===sis),P=plantas>1?dos:uno,tandas=comprar?[inv,...TANDAS[plantas>1?2:1].map((t,i)=>tienda(s,inv,t,semilla-1+(plantas>1?i:+(i>2)),ancho,alto))]:[inv],vistas=new Set(ya),grupos=[];let falta=null;
  for(const i of tandas){const r=P.proponer(s,i,{ancho,alto},{ms:Math.round(ms*(comprar?.55:1)),semilla,max:60});falta=r.falta;
   grupos.push(r.propuestas.map(p=>({...p,compra:compra(cuenta(p),inv)})))}
  // Pudiendo comprar, las vías sin cerrar sobran en cuanto hay algo cerrado.
  if(comprar&&grupos.some(g=>g.some(p=>p.tipo!=="linea")))for(const i in grupos)grupos[i]=grupos[i].filter(p=>p.tipo!=="linea");
  // Una de cada tanda por turno, para que haya de todos los tamaños; primero las que se distinguen de verdad de las ya elegidas.
  const l=[],casi=(p,q)=>p.tipo===q.tipo&&p.desvios===q.desvios&&Math.abs(p.largo-q.largo)<.07*q.largo;
  for(const exige of[true,false])for(let k=0;k<60;k++)for(const g of grupos){const p=g[k];if(!p||l.length>=(exige?max:Math.min(max,2)))continue;const f=p.tipo+JSON.stringify(Object.entries(cuenta(p)).sort());
   if(vistas.has(f)||exige&&(l.some(q=>casi(p,q))||l.filter(q=>q.tipo===p.tipo).length>=3))continue;vistas.add(f);l.push({...p,firma:f})}
  if(comprar)l.sort((a,b)=>a.compra-b.compra);
  return{propuestas:l,falta:l.some(p=>p.tipo!=="linea")?null:falta||(ya.length?{motivo:"vistas"}:null)}}
 return{busca,cuenta}})();
if(typeof module!=="undefined")module.exports=Obrero;
else self.onmessage=e=>{let r;try{r=Obrero.busca(e.data)}catch{r={propuestas:[],falta:{motivo:"error"}}}self.postMessage(r)};
