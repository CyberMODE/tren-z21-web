// node test/probar_enlaces.js   los desvíos que se dan de frente se mueven juntos (con el circuito y el código de verdad)
"use strict";
const fs=require("fs"),path=require("path"),w=f=>fs.readFileSync(path.join(__dirname,"../web",f),"utf8"),t=w("tracks.html");
const trozo=(a,b)=>{const i=t.indexOf(a),j=t.indexOf(b,i);if(i<0||j<0)throw Error("no encuentro "+a);return t.slice(i,j)};
const hace=new Function(w("circuitos.js")+`;const C=CIRCUITOS.track4,N=C.nodos,V=C.vias,junto={};V.forEach((v,i)=>{for(const n of[v[0],v[1]])(junto[n]??=[]).push(i)});
let e={desvios:{}};${trozo("const triple=","// Cómo se ponen los dos")}${trozo("let enlacesDe=","const hazRed=")};
return{C,hazEnlaces,con:(dirs,pos)=>{e={desvios:Object.fromEntries(C.desvios.map((d,k)=>[d.id,{dir:dirs?.[d.id]??k+1,motor:true}]))};return conCompanas(pos)}}`)();
let fallos=0;const orden=o=>JSON.stringify(Object.entries(o).sort()),igual=(n,a,b)=>{const v=orden(a)===orden(b);console.log((v?"bien ":"MAL  ")+n+(v?"":"  "+orden(a)));if(!v)fallos++};
igual("enlaces del plano",hace.hazEnlaces(),{TO6:"TO4",TO4:"TO6",TO8:"TO7",TO7:"TO8",TO0:"TO1",TO1:"TO0",TO10:"TO5",TO5:"TO10"});
igual("triple a la vía 1",hace.con(null,{TO10:"d",TO11:"r"}),{TO10:"d",TO11:"r",TO5:"d"});
igual("triple a la vía 2",hace.con(null,{TO10:"r",TO11:"r"}),{TO10:"r",TO11:"r",TO5:"r"});
igual("triple a la vía 3",hace.con(null,{TO10:"r",TO11:"d"}),{TO10:"r",TO11:"d",TO5:"r"});
igual("el de enfrente, desviado: el triple entero",hace.con(null,{TO5:"d"}),{TO5:"d",TO10:"d",TO11:"r"});
igual("el de enfrente, recto",hace.con(null,{TO5:"r"}),{TO5:"r",TO10:"r"});
for(const[a,b]of[["TO6","TO4"],["TO8","TO7"],["TO0","TO1"]])for(const q of"rd"){igual(`${a} ${q}`,hace.con(null,{[a]:q}),{[a]:q,[b]:q});igual(`${b} ${q}`,hace.con(null,{[b]:q}),{[a]:q,[b]:q})}
for(const x of["TO3","TO9","TO2"])igual(x+" va solo",hace.con(null,{[x]:"d"}),{[x]:"d"});
igual("lo pedido manda",hace.con(null,{TO0:"d",TO1:"r"}),{TO0:"d",TO1:"r"});
igual("no contradice lo pedido",hace.con(null,{TO11:"d",TO5:"d"}),{TO11:"d",TO5:"d"});
igual("un cable para dos motores",hace.con({TO0:9,TO1:9},{TO0:"d",TO1:"d"}),{TO0:"d",TO1:"d"});
igual("arrastra al que comparte dirección",hace.con({TO1:20,TO9:20},{TO0:"d"}),{TO0:"d",TO1:"d",TO9:"d"});
console.log(fallos?fallos+" fallos":"Todo bien.");process.exit(fallos?1:0);
