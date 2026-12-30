// node test/probar_obrero.js   comprando lo que falte: que cada propuesta se pueda montar y que la cuenta de la compra salga
"use strict";
const O=require("../web/obrero.js"),V=require("../web/vias.js"),val={1:require("./probar_proponer.js").valida,2:require("./probar_niveles.js").valida};let mal=0,n=0;
for(const sis of["fleischmann","kato","peco-setrack"])for(const plantas of[1,2])for(const[ancho,alto]of[[1000,600],[1700,850]])for(const semilla of[1,2]){const s=V.find(s=>s.id===sis),c=s.piezas.find(p=>p.t==="c").r,inv=semilla>1?{[c]:5}:{};
 const r=O.busca({sis,inv,ancho,alto,plantas,comprar:true,semilla});
 for(const p of r.propuestas){n++;const k=O.cuenta(p),f=val[plantas](s,k,{ancho,alto},p),q=Object.entries(k).reduce((t,[r,n])=>t+Math.max(0,n-(inv[r]||0)),0);if(q!==p.compra)f.push("compra "+p.compra+" ≠ "+q);if(p.tipo==="linea")f.push("sin cerrar");if(f.length){mal++;console.log("MAL",sis,plantas,ancho,alto,semilla,p.tipo,f.slice(0,3).join("; "))}}
 if(!r.propuestas.length&&(plantas===1||ancho>1500)){mal++;console.log("MAL sin propuestas",sis,plantas,ancho,alto,semilla,JSON.stringify(r.falta))}}
console.log(mal?mal+" fallos de "+n:"Todo bien: "+n);process.exit(mal?1:0);
