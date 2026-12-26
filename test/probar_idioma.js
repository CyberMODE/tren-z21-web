// node test/probar_idioma.js   comprueba el traductor de web/idioma.js y las tablas de textos
"use strict";
const fs=require("fs"),path=require("path"),Idioma=require("../web/idioma.js");
let mal=0,n=0;const ok=(a,b,t)=>{n++;if(a!==b){mal++;console.log("MAL  "+t+": «"+a+"» en vez de «"+b+"»")}};
const T=Idioma.traductor({"Vía parada":"Track stopped","Quedan {0} de {1}.":"{0} of {1} left.","{0} de {1}":"{0} of {1}","Tren {0}{1}":"Train {0}{1}","Señal del cantón {0}: {1}":"Block {0} signal: {1}","una foto":"one photo","{0} fotos":"{0} photos","Quitar {0} ahora":"Remove {0} now","(sin leer)":"(not read)","{0} · {1}":"{0} · {1}"});
ok(T("Vía parada"),"Track stopped","fijo");ok(T("  Vía\n parada "),"  Track stopped ","espacios");
ok(T("Quedan 3 de 8."),"3 of 8 left.","huecos");ok(T("Señal del cantón 4: Vía parada"),"Block 4 signal: Track stopped","hueco traducido");
ok(T("Quitar una foto ahora"),"Remove one photo now","trozo fijo");ok(T("Quitar 3 fotos ahora"),"Remove 3 photos now","trozo con molde");
ok(T("Estación de Vigo"),"Estación de Vigo","nombre propio");ok(T("12,5 MB de 16 MB"),"12,5 MB of 16 MB","cifras");ok(T("(sin leer)"),"(not read)","paréntesis");
ok(T("3. Vía parada (142 cm)"),"3. Track stopped (142 cm)","compuesto");ok(T("Vía parada, F4 · Vía parada"),"Track stopped, F4 · Track stopped","compuesto doble");ok(T(""),"","vacío");ok(T("12"),"12","solo cifras");ok(T("$& {0}"),"$& {0}","signos raros");
const es=JSON.parse(fs.readFileSync(path.join(__dirname,"../idiomas/es.json"),"utf8"));
for(const id of ["gl","en"]){const f=path.join(__dirname,`../web/textos-${id}.js`);let tabla;new Function("Idioma",fs.readFileSync(f,"utf8"))({textos:x=>tabla=x});
  const t=Idioma.traductor(tabla);let peor=0,igual=0;
  for(const {texto} of es){let i=0;const valores=[];const lleno=texto.replace(/\{\d+\}/g,()=>{valores.push(String(11+i++*11));return valores[valores.length-1]});
    const t0=performance.now(),r=t(lleno);peor=Math.max(peor,performance.now()-t0);if(r===lleno)igual++;
    n++;for(const v of valores)if(!r.includes(v)){mal++;console.log("MAL  "+id+": falta "+v+" en «"+r+"»")}}
  console.log(id+": "+Object.keys(tabla).length+" textos, "+igual+" iguales al español, el más lento "+peor.toFixed(2)+" ms")}
console.log(mal?mal+" MAL":"Todo bien: "+n);process.exit(mal?1:0);
