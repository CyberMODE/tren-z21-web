// node test/probar_trazado.js [trazado.js]   geometría del editor de circuitos
"use strict";
const T=require(require("path").resolve(process.argv[2]||__dirname+"/../web/trazado.js"));
let mal=0,n=0;const di=(q,v,x="")=>{n++;if(!v){mal++;console.log("MAL  "+q,x)}};
const cerca=(a,b,e=.01)=>Math.abs(a-b)<=e,ang=(a,b,e=.01)=>Math.abs(T.gira(a-b))<=e;
const pose=(q,p,r,e=.01)=>di(q,p&&cerca(p[0],r[0],e)&&cerca(p[1],r[1],e)&&ang(p[2],r[2],e),JSON.stringify(p)+" ≠ "+JSON.stringify(r));
di("gira",T.gira(190)===-170&&T.gira(-190)===170&&T.gira(180)===180&&T.gira(-180)===180&&T.gira(720)===0);
pose("componer",T.componer([10,5,90],[3,0,15]),[10,8,105]);
pose("inversa",T.componer([10,5,37],T.inversa([10,5,37])),[0,0,0]);
// formas
const recta=T.forma({t:"r",L:111}),c=T.forma({t:"c",R:192,A:45}),cv=T.forma({t:"c",R:192,A:45},{espejo:true});
di("recta",recta.puertos.length===2&&recta.rutas.length===1&&cerca(recta.rutas[0].largo,111));
pose("recta fin",recta.puertos[1],[111,0,0]);pose("entrada",recta.puertos[0],[0,0,180]);
pose("curva gira a la derecha (y hacia abajo)",c.puertos[1],[135.7645,56.2355,45]);pose("espejo",cv.puertos[1],[135.7645,-56.2355,-45]);
di("largo de la curva",cerca(c.rutas[0].largo,150.7964));
di("puntos de la curva sobre el arco",c.rutas[0].pts.length>=8&&c.rutas[0].pts.every(p=>cerca(Math.hypot(p[0],p[1]-192),192,.01)));
const tope=T.forma({t:"b",L:57.5});di("tope",tope.puertos.length===1&&tope.rutas[0].b===-1&&cerca(tope.rutas[0].largo,57.5));
const d=T.forma({t:"d",ramas:[[111,0,0],[111,-16.8,-15]]});
di("desvío",d.puertos.length===3&&d.rutas.length===2&&d.rutas.every(r=>r.a===0));
di("rama desviada: arco y recta",cerca(d.rutas[1].largo,112.66,.03),d.rutas[1].largo);pose("salida desviada",d.puertos[2],[111,-16.8,-15]);
const p1=d.rutas[1].pts;di("rama sin quiebros",p1.slice(2).every((p,i)=>{const a=p1[i],b=p1[i+1];return Math.abs(T.gira((Math.atan2(p[1]-b[1],p[0]-b[0])-Math.atan2(b[1]-a[1],b[0]-a[0]))*180/Math.PI))<4}));
const x=T.forma({t:"x",puertos:[[0,0,180],[111,0,0],[1.891,14.364,165],[109.109,-14.364,-15]],rutas:[[0,1],[2,3]]});
di("cruce",x.puertos.length===4&&cerca(x.rutas[1].largo,111,.05)&&x.rutas[1].a===2&&x.rutas[1].b===3);
const xe=T.forma({t:"x",puertos:[[0,0,180],[111,0,0],[1.891,14.364,165],[109.109,-14.364,-15]],rutas:[[0,1],[2,3]]},{espejo:true});pose("cruce en espejo",xe.puertos[3],[109.109,14.364,15]);
const pl=T.forma({t:"p",N:48,R:126});di("placa giratoria",pl.puertos.length===48&&pl.rutas.length===24);pose("placa, entrada",pl.puertos[0],[0,0,180]);pose("placa, enfrente",pl.puertos[24],[252,0,0]);pose("placa, un cuarto",pl.puertos[12],[126,-126,-90]);
di("placa: cada puerto mira hacia fuera",pl.puertos.every(p=>ang(p[2],Math.atan2(p[1],p[0]-126)*180/Math.PI,.01)));
const f=T.forma({t:"f",max:777},{fin:[300,80,20]});pose("flexible",f.puertos[1],[300,80,20]);di("flexible: largo y radio",f.rutas[0].largo>310&&f.rutas[0].largo<330&&f.rutas[0].radio>100&&f.rutas[0].radio<2000,JSON.stringify([f.rutas[0].largo,f.rutas[0].radio]));
const fr=T.forma({t:"f",max:777});pose("flexible sin forma",fr.puertos[1],[200,0,0]);di("flexible recta: radio infinito",fr.rutas[0].radio===Infinity);
// colocar
pose("colocar",T.colocar(recta,0,[50,60,90]),[50,60,90]);pose("colocar por la salida",T.colocar(recta,1,[0,0,0]),[111,0,180]);
const cadena=(formas,sal=[0,0,0])=>{let q=sal;for(const[g,e=0,s=1]of formas){const p=T.colocar(g,e,q);q=T.componer(p,g.puertos[s])}return q};
pose("8 curvas cierran el círculo",cadena(Array(8).fill([c])),[0,0,0]);
pose("óvalo",cadena([...Array(4).fill([c]),[recta],...Array(4).fill([c]),[recta]]),[0,0,0]);
// dos desvíos unidos por la rama: vías paralelas a 33,6
const s=T.componer([0,0,0],d.puertos[2]),q2=T.colocar(d,2,s);di("diagonal a 33,6 mm",cerca(q2[1],-33.6)&&ang(q2[2],180));
// uniones: [{p:pose, f:forma, z:nivel}]
const l=[{p:[0,0,0],f:recta,z:0},{p:[111,0,0],f:recta,z:0},{p:[222.4,.3,.5],f:c,z:0},{p:[111,0,0],f:recta,z:1},{p:[111,0,40],f:c,z:0}];
const u=T.uniones(l);
di("uniones",u.uniones.length===2&&u.uniones.some(k=>JSON.stringify(k.slice(0,4))==="[0,1,1,0]")&&u.uniones.some(k=>JSON.stringify(k.slice(0,4))==="[1,1,2,0]"),JSON.stringify(u.uniones));
di("hueco de la unión",cerca(u.uniones.find(k=>k[0]===1)[4],.5,.001));
di("extremos libres",u.libres.length===6&&u.libres.every(k=>k.length===2)&&u.libres.some(k=>k[0]===3&&k[1]===0),JSON.stringify(u.libres));
di("tolerancia",T.uniones(l,{mm:.1,grados:.1}).uniones.length===1);
di("grupo",JSON.stringify([...T.grupo(5,u.uniones,0)].sort())==="[0,1,2]"&&JSON.stringify([...T.grupo(5,u.uniones,3)])==="[3]");
di("alturas",T.uniones([{p:[0,0,0],f:recta,z:[0,5]},{p:[111,0,0],f:recta,z:[7,9]},{p:[111,0,0],f:recta,z:[20,20]}],{dz:3}).uniones.length===1);
// rápido con muchas piezas
const mucho=Array.from({length:600},(_,i)=>({p:[i%30*120,(i/30|0)*40,0],f:recta,z:0}));let t0=Date.now();T.uniones(mucho);di("600 piezas en menos de 60 ms",Date.now()-t0<60,Date.now()-t0);
// cerrar: ¿qué piezas llevan de un extremo a otro?  desde y hasta son poses de extremos libres (miran hacia fuera)
const juego=[{r:"222",t:"r",L:222},{r:"111",t:"r",L:111},{r:"57",t:"r",L:57.5},{r:"55",t:"r",L:55.5},{r:"27",t:"r",L:27.75},{r:"R1-45",t:"c",R:192,A:45},{r:"R1-15",t:"c",R:192,A:15},{r:"R2-45",t:"c",R:225.6,A:45},{r:"R4-30",t:"c",R:430,A:30},{r:"R4-15",t:"c",R:430,A:15}];
const comprueba=(q,desde,hasta,max=6,op={})=>{const t=Date.now(),r=T.cerrar(juego,desde,hasta,max,op),ms=Date.now()-t;di(q+" tiempo",ms<1500,ms);if(!r){di(q+": encuentra",false);return null}
 const fin=cadena(r.map(k=>[T.forma(juego.find(j=>j.r===k.r),{espejo:k.espejo})]),desde);const meta=[hasta[0],hasta[1],hasta[2]+180];
 di(q+": llega",Math.hypot(fin[0]-meta[0],fin[1]-meta[1])<=(op.mm??1)+1e-6&&ang(fin[2],meta[2],(op.grados??1)+1e-6),JSON.stringify([fin,meta,r]));return r};
let r=comprueba("una recta",[0,0,0],[111,0,180]);di("la más corta en piezas",r&&r.length===1&&r[0].r==="111");
r=comprueba("tres piezas",[0,0,0],[305.25,0,180]);di("tres o menos",r&&r.length<=3);
r=comprueba("media vuelta",[0,0,0],[0,384,0]);di("cuatro curvas",r&&r.length===4&&r.every(k=>k.r==="R1-45"&&!k.espejo));
r=comprueba("media vuelta a la izquierda",[10,20,90],[10+384,20,90]);di("cuatro curvas en espejo",r&&r.length===4&&r.every(k=>k.espejo));
const S1=cadena([[T.forma(juego[8])],[T.forma(juego[1])],[T.forma(juego[8],{espejo:true})],[T.forma(juego[3])]],[40,70,33]);r=comprueba("una ese girada",[40,70,33],[S1[0],S1[1],S1[2]+180]);di("cuatro o menos",r&&r.length<=4);
const S2=cadena([[T.forma(juego[5])],[T.forma(juego[0])],[T.forma(juego[9])],[T.forma(juego[5])],[T.forma(juego[4])],[T.forma(juego[9],{espejo:true})]]);r=comprueba("seis piezas",[0,0,0],[S2[0],S2[1],S2[2]+180]);di("seis o menos",r&&r.length<=6);
di("imposible",T.cerrar(juego,[0,0,0],[13,0,180],4)===null);
di("ya cerrado: ninguna pieza",JSON.stringify(T.cerrar(juego,[0,0,0],[.2,0,180],4))==="[]");
// El catálogo: todo se construye, sin referencias repetidas, y cada mano es el espejo de la otra.
const V=require("../web/vias.js"),F=(s,r,o)=>T.forma(V.find(x=>x.id===s).piezas.find(p=>p.r===r),o);
for(const s of V){di(s.id+" sin repetir",new Set(s.piezas.map(p=>p.r)).size===s.piezas.length);
 for(const p of s.piezas){const g=T.forma(p),q=[...g.puertos.flat(),...g.rutas.flatMap(r=>[r.largo,...r.pts.flat()])];di(s.id+" "+p.r,q.every(Number.isFinite)&&g.rutas.length&&g.rutas.every(r=>r.radio>60),JSON.stringify(g.rutas.map(r=>r.radio)))}}
for(const[s,r,k]of[["fleischmann","9120",8],["fleischmann","9130",12],["kato","20-100",8],["kato","20-140",12],["peco-setrack","ST-3",16],["peco-setrack","ST-17",8]])pose("círculo "+r,cadena(Array(k).fill([F(s,r)])),[0,0,0]);
for(const[s,r,e,x=.1]of[["fleischmann","9170",33.6],["kato","20-202",49,.1],["peco-setrack","ST-6",34.92],["peco-55","SL-E396F",26.5],["peco-80","SL-396",26.52]]){const f=F(s,r),q=T.colocar(f,2,f.puertos[2]);di("paralelas "+r,cerca(Math.abs(q[1]),e,x),q[1])}
console.log(mal?mal+" fallos de "+n:"Todo bien: "+n);process.exit(mal?1:0);
