// node test/probar_mov.js [archivo]   comprueba extraerAac de web/volumen.js con vídeos hechos con ffmpeg y con Apple
"use strict";
const fs=require("fs"),os=require("os"),path=require("path"),{execFileSync}=require("child_process");
const {extraerAac}=require(path.resolve(process.argv[2]||path.join(__dirname,"../web/volumen.js")));
const d=fs.mkdtempSync(path.join(os.tmpdir(),"mov-")),f=n=>path.join(d,n),ff=(...a)=>execFileSync("ffmpeg",["-y","-loglevel","error",...a]);
let fallos=0;const mira=(n,v,x)=>{console.log((v?"bien ":"MAL  ")+n+(v?"":"  "+x));if(!v)fallos++};
const video=["-f","lavfi","-i","testsrc=s=320x180:r=30"],tono=(hz,c)=>["-f","lavfi","-i",`aevalsrc=${Array(c).fill("0.3*sin(2*PI*700*t)*(0.5+0.5*sin(2*PI*0.7*t))").join("|")}:s=${hz}`],h=["-t","6","-c:v","libx264","-pix_fmt","yuv420p","-c:a","aac"];
// tramas ADTS -> [{indice de frecuencia, canales, carga}]
function tramas(b){const r=[];for(let i=0;i<b.length;){if(b[i]!==255||(b[i+1]&0xf6)!==0xf0)throw Error("sin sincronía en "+i);const cab=b[i+1]&1?7:9,n=(b[i+3]&3)<<11|b[i+4]<<3|b[i+5]>>5;if(n<cab||i+n>b.length)throw Error("trama mala en "+i);r.push({p:b[i+2]>>6,f:b[i+2]>>2&15,c:(b[i+2]&1)<<2|b[i+3]>>6,x:b.subarray(i+cab,i+n)});i+=n}return r}
async function compara(nombre,archivo){try{const r=await extraerAac(new Blob([fs.readFileSync(archivo)]));if(!r)return mira(nombre,false,"null");
  const a=tramas(new Uint8Array(r));ff("-i",archivo,"-map","0:a:0","-c","copy","-f","adts",f("ref.aac"));const b=tramas(fs.readFileSync(f("ref.aac")));
  mira(`${nombre} (${a.length} tramas)`,a.length===b.length&&a.every((t,i)=>t.p===b[i].p&&t.f===b[i].f&&t.c===b[i].c&&Buffer.compare(t.x,b[i].x)===0),a.length+" frente a "+b.length)}catch(e){mira(nombre,false,e.stack)}}
(async()=>{
  ff(...video,...tono(48000,2),...h,f("a.mov"));await compara("mov estéreo 48 kHz, índice al final",f("a.mov"));
  ff(...video,...tono(44100,1),...h,"-movflags","+faststart",f("b.mov"));await compara("mov mono 44,1 kHz, índice delante",f("b.mov"));
  ff("-i",f("a.mov"),"-c","copy",f("c.mp4"));await compara("mp4",f("c.mp4"));
  ff(...tono(44100,1),"-t","6","-c:a","aac",f("d.m4a"));await compara("m4a, solo sonido",f("d.m4a"));
  try{execFileSync("avconvert",["--source",f("a.mov"),"--output",f("e.mov"),"--preset","PresetPassthrough","--replace"],{stdio:"ignore"});await compara("mov escrito por Apple",f("e.mov"))}catch(e){console.log("(sin avconvert: "+e.message.slice(0,60)+")")}
  ff(...video,"-t","2","-c:v","libx264",f("m.mov"));mira("vídeo mudo: null",await extraerAac(new Blob([fs.readFileSync(f("m.mov"))]))===null);
  ff(...tono(44100,1),"-t","1",f("w.wav"));mira("wav: null",await extraerAac(new Blob([fs.readFileSync(f("w.wav"))]))===null);
  mira("vacío: null",await extraerAac(new Blob([]))===null);mira("basura: null",await extraerAac(new Blob([Buffer.alloc(5000,0x41)]))===null);
  {const x=fs.readFileSync(f("a.mov"));let r="error";try{r=await extraerAac(new Blob([x.subarray(0,x.length>>1)]))}catch{}mira("cortado por la mitad: null",r===null,r)}
  {const x=fs.readFileSync(f("a.mov")),b=new Blob([x]);let leido=0;const s=b.slice.bind(b);b.slice=(i,j)=>{leido+=(j??b.size)-i;return s(i,j)};b.arrayBuffer=()=>{throw Error("no leas el vídeo entero")};let r=null;try{r=await extraerAac(b)}catch(e){r=null}mira("no lee el vídeo entero",r&&leido<x.length,leido+" de "+x.length)}
  fs.rmSync(d,{recursive:true});console.log(fallos?fallos+" fallos":"Todo bien.");process.exit(fallos?1:0)})();
