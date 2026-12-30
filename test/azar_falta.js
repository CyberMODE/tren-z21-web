// node test/azar_falta.js [veces] [semilla]   si se compra lo que dice que falta, o se usa el tablero que dice, tiene que salir un circuito
"use strict";
const V=require("../web/vias.js"),U=require("../web/proponer.js"),D=require("../web/niveles.js");let e=+(process.argv[3]||5);const az=()=>(e=(e*1103515245+12345)%2147483648)/2147483648;
const c={},mal=[];
for(let i=0;i<+(process.argv[2]||60);i++){const s=V[Math.floor(az()*3)],inv={};for(const p of s.piezas)if(az()<.4)inv[p.r]=Math.floor(az()*(p.t==="c"?9:6));
 for(const[q,P]of[["una",U],["dos",D]]){const tab={ancho:Math.round(300+az()*1600),alto:Math.round(250+az()*700)},r=P.proponer(s,inv,tab,{ms:300,semilla:1}),f=r.falta;if(!f)continue;
  const k=q+" "+f.motivo;c[k]=(c[k]||0)+1;let j=inv,t=tab;if(f.motivo==="curvas"){j={...inv,[f.r]:(inv[f.r]||0)+f.n};t={ancho:3000,alto:3000}}else if(f.motivo==="espacio")t={ancho:f.ancho,alto:f.alto};else if(f.motivo==="piezas"){t={ancho:4000,alto:3000}}else continue;
  const v=P.proponer(s,j,t,{ms:900,semilla:1}).propuestas.some(p=>p.tipo!=="linea");if(f.motivo==="piezas"?v:!v)mal.push([k,s.id,tab,f,inv])}}
console.log(JSON.stringify(c),"mienten",mal.length);mal.slice(0,5).forEach(m=>console.log(JSON.stringify(m)));process.exit(mal.length?1:0);
