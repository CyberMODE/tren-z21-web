// Catálogo de vías de escala N para el editor (/editor). Medidas en milímetros y grados; y hacia abajo, ángulo positivo a la derecha.
// t: r recta · c curva · d desvío (ramas) · x cruce (puertos y rutas) · p placa giratoria · b topera · f flexible.  m: con motor.  n: nombre propio.
"use strict";
const VIAS=(()=>{
 const r=(ref,L,n)=>({r:ref,t:"r",L,...(n?{n}:{})}),c=(ref,R,A)=>({r:ref,t:"c",R,A}),b=(ref,L)=>({r:ref,t:"b",L}),f=(ref,max)=>({r:ref,t:"f",max});
 // Desvíos: largo de la recta y salida desviada. Uno a cada mano.
 const mano=(izq,der,L,x,y,a,o={})=>[{r:izq,t:"d",lado:"i",ramas:[[L,0,0],[x,-y,-a]],...o},{r:der,t:"d",lado:"d",ramas:[[L,0,0],[x,y,a]],...o}];
 const curvo=(izq,der,p,q)=>[{r:izq,t:"d",lado:"i",n:"Desvío curvo",ramas:[p,q].map(([x,y,a])=>[x,-y,-a])},{r:der,t:"d",lado:"d",n:"Desvío curvo",ramas:[p,q]}];
 const ygriega=(ref,x,y,a)=>({r:ref,t:"d",n:"Desvío en Y",ramas:[[x,-y,-a],[x,y,a]]});
 const rad=a=>a*Math.PI/180;
 // Cruce: dos rectas que se cortan en el centro; con ángulo negativo, la segunda sale hacia la izquierda.
 const cruce=(ref,L,A,L2=L,n)=>{const h=L2/2,x=h*Math.cos(rad(A)),y=h*Math.sin(rad(A));return{r:ref,t:"x",A:Math.abs(A),...(n?{n}:{}),...(A<0?{lado:"i"}:Math.abs(A)<90?{lado:"d"}:{}),puertos:[[0,0,180],[L,0,0],[L/2-x,-y,A-180],[L/2+x,y,A]],rutas:[[0,1],[2,3]]}};
 const union=(p,dos)=>({...p,n:dos?"Cruce de unión doble":"Cruce de unión sencilla",rutas:[...p.rutas,[0,3],...(dos?[[2,1]]:[])]});
 const diagonal=(ref,L,e,rutas,n,lado)=>({r:ref,t:"x",n,...(lado?{lado}:{}),puertos:[[0,0,180],[L,0,0],[0,e,180],[L,e,0]],rutas:[[0,1],[2,3],...rutas]});
 return[
 {id:"fleischmann",nombre:"Fleischmann piccolo",nota:"Con balasto",ancho:16,piezas:[
  r("9100",222),r("9101",111),r("9102",57.5),r("9103",55.5),r("9104",27.75),r("9112",111,"Desenganchador eléctrico"),r("9114",111,"Desenganchador"),r("9119",55.5,"Vía de contacto"),r("9108",111,"Vía de conexión"),
  c("9120",192,45),c("9122",192,15),c("9123",192,7.5),c("9125",225.6,45),c("9127",225.6,15),c("9128",225.6,7.5),c("9130",396.4,30),c("9131",396.4,15),c("9135",430,30),c("9136",430,15),
  ...mano("9170","9171",111,111,16.8,15),...mano("9178","9179",111,111,16.8,15,{m:1}),...mano("9168","9169",111,111,16.8,15,{n:"Desvío, corazón con corriente"}),
  {r:"9157",t:"d",n:"Desvío triple",ramas:[[111,0,0],[111,-16.8,-15],[111,16.8,15]]},
  cruce("9162",111,-15),cruce("9163",111,15),cruce("9161",115,30),union(cruce("9184",111,-15),1),union(cruce("9185",111,15),1),
  {r:"9152",t:"p",N:48,R:126,n:"Placa giratoria",foso:91.5},b("9116",57.5),f("9106",777)]},
 {id:"kato",nombre:"Kato Unitrack",nota:"Vía única",ancho:18.5,piezas:[
  r("20-000",248),r("20-010",186),r("20-020",124),r("20-030",64),r("20-040",62),r("20-091 A",45.5),r("20-092 A",38),r("20-092 B",33),r("20-091 B",29),r("20-041",62,"Vía de conexión"),r("20-032",64,"Desenganchador"),r("20-021",124,"Paso a nivel"),r("20-050",78,"Recta ajustable 78–108 mm"),
  c("20-176",117,45),c("20-174",150,45),c("20-172",183,45),c("20-170",216,45),c("20-171",216,15),c("20-100",249,45),c("20-101",249,15),c("20-110",282,45),c("20-111",282,15),c("20-120",315,45),c("20-121",315,15),c("20-132",348,45),c("20-130",348,30),c("20-140",381,30),c("20-160",481,15),c("20-150",718,15),
  ...mano("20-220","20-221",126,124,16.32,15,{m:1,n:"Desvío n.º 4"}),r("S60L",60,"Recta del desvío n.º 4 izquierdo"),r("S60R",60,"Recta del desvío n.º 4 derecho"),...mano("20-202","20-203",186,186,24.49,15,{m:1,n:"Desvío n.º 6"}),...mano("20-241","20-240",124,106.07,43.93,45,{n:"Desvío compacto R 150"}),{...ygriega("20-222",124,16.32,15),m:1},
  cruce("20-300",186,-15,189.2),cruce("20-301",186,15,189.2),cruce("20-320",124,90),
  diagonal("20-210",310,33,[[0,3],[2,1]],"Doble diagonal"),diagonal("20-230",248,33,[[2,1]],"Diagonal sencilla","i"),diagonal("20-231",248,33,[[0,3]],"Diagonal sencilla","d"),
  b("20-063",66),b("20-035",50),b("20-060",35)]},
 {id:"peco-setrack",nombre:"Peco Setrack",nota:"Código 80",ancho:14,piezas:[
  r("ST-11",174),r("ST-1",87),r("ST-2",58),r("ST-43",22),
  c("ST-12",228,45),c("ST-3",228,22.5),c("ST-4",228,11.25),c("ST-15",263.5,45),c("ST-14",263.5,22.5),c("ST-47",263.5,11.25),c("ST-17",298.5,45),c("ST-16",298.5,22.5),c("ST-19",333.4,45),c("ST-18",333.4,22.5),
  ...mano("ST-6","ST-5",87,87,17.46,22.5),...curvo("ST-45","ST-44",[136.23,22.72,22.5],[146.39,44.41,33.75]),
  {r:"ST-51",t:"x",A:22.5,lado:"i",puertos:[[0,0,180],[87,0,0],[0,17.46,157.5],[87,-17.46,-22.5]],rutas:[[0,1],[2,3]]},{r:"ST-50",t:"x",A:22.5,lado:"d",puertos:[[0,0,180],[87,0,0],[0,-17.46,-157.5],[87,17.46,22.5]],rutas:[[0,1],[2,3]]},cruce("ST-7",91,25),f("SL-300",914)]},
 {id:"peco-55",nombre:"Peco Streamline 55",nota:"Código 55, «finescale»",ancho:14,piezas:[
  f("SL-300F",914),...mano("SL-E392F","SL-E391F",123,123,13.25,10,{n:"Desvío corto"}),...mano("SL-E396F","SL-E395F",137,137,13.25,10,{n:"Desvío mediano"}),...mano("SL-E389F","SL-E388F",164,162.88,13.25,10,{n:"Desvío largo"}),ygriega("SL-E397F",124,6.63,5),
  ...curvo("SL-E387F","SL-E386F",[155.88,13.38,9.815],[153.62,26.58,19.633]),{r:"SL-E399F",t:"d",n:"Desvío triple",ramas:[[153.25,0,0],[153.25,-13.29,-10],[125.51,13.34,10]]},
  cruce("SL-E394F",154,10),cruce("SL-E393F",103.7,20),union(cruce("SL-E380F",154,10)),union(cruce("SL-E390F",154,10),1),diagonal("SL-E383F",270.84,-26.5,[[0,3],[2,1]],"Doble diagonal")]},
 {id:"peco-80",nombre:"Peco Streamline 80",nota:"Código 80",ancho:14,piezas:[
  f("SL-300",914),...mano("SL-396","SL-395",123.7,123.7,13.26,14,{n:"Desvío mediano"}),...mano("SL-389","SL-388",160,160,13.26,8,{n:"Desvío largo"}),ygriega("SL-397",127,6.63,4),...curvo("SL-387","SL-386",[155.88,13.38,9.815],[153.62,26.58,19.633]),cruce("SL-394",187,8)]}];
})();
if(typeof module!=="undefined")module.exports=VIAS;
