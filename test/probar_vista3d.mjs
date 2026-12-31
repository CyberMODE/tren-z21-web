// La vista 3D (web/vista3d.js) sin pantalla: todo menos pintar.  node test/probar_vista3d.mjs
import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import {createRequire} from 'node:module';import {pathToFileURL} from 'node:url';
process.on('uncaughtException',e=>{console.log('ERROR',e.message,'\n'+(e.stack||'').split('\n').filter(l=>/^ +at/.test(l)).slice(0,6).join('\n'));process.exit(1)});
const web=path.join(import.meta.dirname,'../web'),req=createRequire(import.meta.url),dir=fs.mkdtempSync(path.join(os.tmpdir(),'vista3d-'));
globalThis.Malla=req(web+'/malla.js');const Trazado=req(web+'/trazado.js'),VIAS=req(web+'/vias.js'),N=req(web+'/niveles.js');
const nada=()=>{},oye={},nodo=()=>({style:{},ownerDocument:{addEventListener:nada,removeEventListener:nada,defaultView:{addEventListener:nada,removeEventListener:nada}},clientWidth:1000,clientHeight:600,addEventListener(t,f){(oye[t]??=[]).push(f)},removeEventListener(){},getRootNode:()=>nodo(),setPointerCapture(){},releasePointerCapture(){},getBoundingClientRect:()=>({left:0,top:0,width:1000,height:600}),getContext:()=>({createImageData:(a,b)=>({data:new Uint8ClampedArray(a*b*4)}),putImageData(){}})});
globalThis.document={createElement:nodo};globalThis.requestAnimationFrame=()=>1;globalThis.cancelAnimationFrame=()=>{};globalThis.ResizeObserver=class{observe(){}disconnect(){}};globalThis.devicePixelRatio=2;
fs.writeFileSync(dir+'/tres.mjs',fs.readFileSync(web+'/tres-188.js'));
// La biblioteca de verdad, con un pintor que no pinta.
fs.writeFileSync(dir+'/falso.mjs',`export * from './tres.mjs';export class WebGLRenderer{constructor(){this.shadowMap={};this.info={memory:{},render:{}}}setSize(){}setPixelRatio(){}getPixelRatio(){return 1}render(){}dispose(){}}`);
fs.writeFileSync(dir+'/vista.mjs',fs.readFileSync(web+'/vista3d.js','utf8').replace("'/tres-188.js'","'./falso.mjs'"));
const T=await import(pathToFileURL(dir+'/tres.mjs')),{crea}=await import(pathToFileURL(dir+'/vista.mjs'));
let n=0,mal=0;const ok=(c,t)=>{n++;if(!c){mal++;console.log('MAL',t)}};
// Toda malla que se crea, vigilada: medidas válidas.
const pone=T.Object3D.prototype.add;let mallas=0;T.Object3D.prototype.add=function(...l){for(const o of l)if(o?.geometry){mallas++;const p=o.geometry.attributes.position?.array;ok(p&&p.every(Number.isFinite),'medidas '+o.geometry.type)}return pone.apply(this,l)};
let toque=null;const v=crea(nodo(),{toca:f=>{toque=f(()=>true)}});
const pieza=(s,q,p=[0,0,0],z=0,e=false)=>{const f=Trazado.forma(q,{espejo:e,fin:[200,0,0]});return{t:q.t,p,f,z:Array.isArray(z)?z:f.puertos.map(()=>z),w:s.ancho,R:q.R,foso:q.foso,N:q.N}};
for(const s of VIAS)for(const z of[0,40,-30]){v.dibuja(s.piezas.map((q,i)=>pieza(s,q,[300*(i%8),200+300*Math.floor(i/8),i*7],z)),{ancho:2600,alto:2000});v.agujas(s.piezas.flatMap((q,i)=>'dxp'.includes(q.t)?[{i,giro:3,rutas:q.t==='p'?[]:[Trazado.forma(q).rutas[0]]}]:[]))}
v.dibuja([],{ancho:1200,alto:600});v.agujas([]);ok(mallas>100,'mallas '+mallas);
const S=VIAS[0],inv=Object.fromEntries(S.piezas.filter(q=>'rcd'.includes(q.t)).map(q=>[q.r,20])),c=N.proponer(S,inv,{ancho:2000,alto:1000},{ms:800,semilla:2}).propuestas[0];
v.dibuja(c.piezas.map(q=>{const e=S.piezas.find(x=>x.r===q.r),f=Trazado.forma(e,{espejo:!!q.e});return{...pieza(S,e,[q.x,q.y,q.a],0,!!q.e),z:f.puertos.map((_,i)=>i?q.z+f.rutas[0].largo*q.pe/100:q.z)}}),{ancho:2000,alto:1000});
// Todos los trenes de la lista tienen forma y caben en su largo.
const d=JSON.parse(fs.readFileSync(web+'/trenes.json')),flota=[...d.trenes,...d.vagones.flatMap(x=>x.lleva)];ok(flota.every(x=>x.forma?.t&&/^#[0-9a-f]{6}$/.test(x.forma.c)),'formas de la lista');
const antes=T.Object3D.prototype.add;T.Object3D.prototype.add=function(...l){for(const o of l)if(o?.material?.vertexColors){o.geometry.computeBoundingBox();const b=o.geometry.boundingBox;o.userData.caja=b;ok(b.max.x-b.min.x<=o.userData.largo||b.max.x<90,'largo');ok(b.min.y>-.2&&b.max.y<31&&b.max.z<10&&b.min.z>-10,'bulto '+JSON.stringify(b))}return antes.apply(this,l)};
const coche=(x,k)=>({id:k,coches:[{x:100+k*30,y:100,z:20,a:35,i:2,largo:x.largo,forma:x.forma}]});v.trenes(flota.map(coche));v.trenes(['diesel','coche','cerrado'].map((t,k)=>coche({largo:[110,165,85][k],forma:{t,c:'#cf3a2b'}},k)));
const pos=()=>v.datos().camara;
v.camara({id:0,cabina:false});v.trenes([coche(flota[0],0)]);const a=pos();v.trenes([{...coche(flota[0],0),coches:[{...coche(flota[0],0).coches[0],x:150}]}]);const b=pos();ok(Math.abs(b[0]-a[0]-50)<1e-6&&Math.abs(b[2]-a[2])<1e-6,'seguir: la cámara va con el tren '+[a,b]);
v.camara({id:0,cabina:true});v.trenes([coche(flota[0],0)]);ok(Math.hypot(pos()[0]-100,pos()[2]-100)<70,'cabina');v.trenes([]);v.camara(null);
v.encuadra(true);{const[p,q,r]=[v.enPantalla(0,0),v.enPantalla(2000,0),v.enPantalla(0,1000)];ok(p[0]<q[0]&&p[1]<r[1]&&Math.abs(p[1]-q[1])<3,'desde arriba, sin espejo');for(const[x,y]of[p,q,r])ok(x>0&&x<1000&&y>0&&y<600,'cabe el tablero '+[x,y])}
v.encuadra();for(const[x,y]of[[0,0],[2000,0],[0,1000],[2000,1000]]){const q=v.enPantalla(x,y);ok(q[0]>0&&q[0]<1000&&q[1]>0&&q[1]<600,'encuadre '+q)}
// Un toque encima de una pieza da esa pieza.
{const i=c.piezas.findIndex(q=>q.z<1&&q.pe===0&&S.piezas.find(x=>x.r===q.r).t==='r'),q=c.piezas[i],L=S.piezas.find(x=>x.r===q.r).L,g=Trazado.componer([q.x,q.y,q.a],[L/2,0,0]),[x,y]=v.enPantalla(g[0],g[1],4),e={isPrimary:true,clientX:x,clientY:y};oye.pointerdown.at(-1)(e);oye.pointerup.at(-1)(e);ok(toque&&Math.hypot(toque.q[0]-g[0],toque.q[1]-g[1])<20,'toque '+JSON.stringify([toque,g]))}
v.acerca(.75);v.tema(true);v.tema(false);v.mide();v.apaga();fs.rmSync(dir,{recursive:true});
console.log(mal?`${mal} de ${n} mal`:`Bien: ${n} comprobaciones`);process.exit(mal?1:0);
