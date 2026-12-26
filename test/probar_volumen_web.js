// node test/probar_volumen_web.js [archivo]   comprueba web/volumen.js con sonidos fabricados
"use strict";
const path=require("path"),{analizarBocinas}=require(path.resolve(process.argv[2]||path.join(__dirname,"../web/volumen.js")));
let fallos=0;const mira=(n,v,d)=>{console.log((v?"bien ":"MAL  ")+n+(v?"":"  "+JSON.stringify(d)));if(!v)fallos++};
const M=[0,3.5,7,10.5,16.5,20,23.5,27];
function azar(s){return()=>{s=s*1664525+1013904223>>>0;return s/2**31-1}}
// dB de cada bocina, null = callada. Las dos primeras notas son de 1 kHz (ponderación A = 0 dB).
function sonido({hz=48000,desde=9.37,db,cola=4,fondo=-70,f=1000,golpe,dur=1.2,retraso=.12}){
  const r=azar(7),x=new Float32Array(Math.round((desde+M[M.length-1]+cola)*hz)),a=10**(fondo/20);for(let i=0;i<x.length;i++)x[i]=a*r();
  M.forEach((m,k)=>{if(db[k]==null)return;const A=Math.SQRT2*10**(db[k]/20),i0=Math.round((desde+m+retraso)*hz);for(let i=0;i<dur*hz&&i0+i<x.length;i++)x[i0+i]+=A*Math.min(1,i/(.03*hz))*Math.sin(2*Math.PI*f*i/hz)});
  if(golpe)for(let i=0;i<.15*hz;i++)x[Math.round(golpe*hz)+i]+=.5*r();return x}
const cerca=(a,b,t)=>a!=null&&Math.abs(a-b)<t;
{const db=[-20,-26,-18,-30,-30.5,-18.4,-25.7,-20.2],r=analizarBocinas(sonido({db}),48000,M);mira("niveles a 48 kHz",r.ok&&db.every((d,i)=>cerca(r.bocinas[i].db,d,.7)),r);mira("encuentra el comienzo",cerca(r.inicio,9.37,.3),r.inicio);mira("destaca sobre el fondo",r.bocinas.every(b=>b.destaca>25),r)}
{const db=[-20,-26,-18,-30,-30,-18,-26,-20],r=analizarBocinas(sonido({db,hz:44100,desde:2.05}),44100,M);mira("niveles a 44,1 kHz",r.ok&&db.every((d,i)=>cerca(r.bocinas[i].db,d,.7)),r)}
{const db=Array(8).fill(-20),r=analizarBocinas(sonido({db,f:100}),48000,M);mira("ponderación A: 100 Hz baja 19,1 dB",r.ok&&r.bocinas.every(b=>cerca(b.db,-39.1,1)),r)}
{const db=Array(8).fill(-20),r=analizarBocinas(sonido({db,f:4000}),48000,M);mira("ponderación A: 4 kHz sube 1 dB",r.ok&&r.bocinas.every(b=>cerca(b.db,-19,1)),r)}
{const db=[-20,null,-18,-24,-24,-18,null,-20],r=analizarBocinas(sonido({db}),48000,M);mira("una callada no se inventa",r.ok&&r.bocinas[1].db===null&&r.bocinas[6].db===null&&cerca(r.bocinas[2].db,-18,.7)&&cerca(r.inicio,9.37,.3),r)}
{const db=[null,-22,-18,-24,-24,-18,-22,null],r=analizarBocinas(sonido({db}),48000,M);mira("callada la primera y la última: no se desplaza",r.ok&&r.bocinas[0].db===null&&r.bocinas[7].db===null&&cerca(r.inicio,9.37,.3)&&cerca(r.bocinas[1].db,-22,.7),r)}
{const db=Array(8).fill(-24),r=analizarBocinas(sonido({db,golpe:4.2}),48000,M);mira("un golpe antes de empezar no engaña",r.ok&&cerca(r.inicio,9.37,.3)&&r.bocinas.every(b=>cerca(b.db,-24,.7)),r)}
{const db=Array(8).fill(-40),r=analizarBocinas(sonido({db,fondo:-52}),48000,M);mira("con ruido de fondo",r.ok&&r.bocinas.every(b=>cerca(b.db,-40,1.2)),r)}
{const db=Array(8).fill(-20),x=sonido({db}).subarray(0,20*48000),r=analizarBocinas(x,48000,M);mira("grabación cortada: lo dice",r.ok===false&&r.motivo==="corta",r)}
{const r=analizarBocinas(sonido({db:Array(8).fill(null)}),48000,M);mira("silencio: lo dice",r.ok===false&&r.motivo==="silencio",r)}
{const db=Array(8).fill(-20),x=sonido({db}).subarray(Math.round(11.5*48000)),r=analizarBocinas(x,48000,M);mira("empezada tarde: lo dice",r.ok===false&&(r.motivo==="corta"||r.motivo==="silencio"),r)}
{const t=Date.now();analizarBocinas(sonido({db:Array(8).fill(-20),desde:60}),48000,M);const ms=Date.now()-t;mira("rápido ("+ms+" ms)",ms<2500,ms)}
console.log(fallos?fallos+" fallos":"Todo bien.");process.exit(fallos?1:0);
