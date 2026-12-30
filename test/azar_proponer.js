// node test/azar_proponer.js [proponer|niveles] [veces] [semilla]   inventarios y tableros al azar en todos los sistemas
"use strict";
const V=require("../web/vias.js"),q=process.argv[2]||"proponer",P=require("../web/"+q+".js"),{valida}=require("./probar_"+q+".js");
let e=+(process.argv[4]||7);const az=()=>(e=(e*1103515245+12345)%2147483648)/2147483648,N=+(process.argv[3]||60);
const cuenta={},fallos=[];let vacias=0,peor=0,sin=0;
for(let i=0;i<N;i++){const s=V[Math.floor(az()*V.length)],inv={},dens=az(),mucho=q==="niveles"?20:12;
 for(const p of s.piezas)if(az()<.25+dens*.6)inv[p.r]=Math.floor(az()*(p.t==="c"?mucho+6:p.t==="r"?mucho:4));
 const tab={ancho:Math.round(400+az()*2200),alto:Math.round(300+az()*1200)},t=Date.now();let r;
 try{r=P.proponer(s,inv,tab,{ms:400,semilla:i+1})}catch(x){fallos.push([s.id,tab,inv,"EXCEPCIÓN "+x.stack.split("\n").slice(0,2).join()]);continue}
 peor=Math.max(peor,Date.now()-t);if(!r.propuestas.length){vacias++;if(!r.falta)sin++}
 for(const p of r.propuestas){cuenta[p.tipo]=(cuenta[p.tipo]||0)+1;const f=valida(s,inv,tab,p);if(f.length)fallos.push([s.id,p.tipo,tab,f.join("; ").slice(0,200)])}}
console.log(q,N,"casos",JSON.stringify(cuenta),"sin propuestas",vacias,"(sin decir por qué",sin+")","peor",peor+" ms","fallos",fallos.length);
fallos.slice(0,8).forEach(f=>console.log(JSON.stringify(f).slice(0,600)));process.exit(fallos.length||sin?1:0);
