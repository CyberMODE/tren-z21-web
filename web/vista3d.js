// El dibujo del Editor en 3D. Solo enseña: ni cambia el dibujo ni manda nada a la maqueta.
// El plano va en milímetros con la «y» hacia abajo; aquí, X = x, Z = y, y la altura hacia arriba.
// Necesita Malla (malla.js) y Trazado (trazado.js), que ya están en la página.
import * as T from '/tres-188.js';
const RAD=Math.PI/180,RUEDA=5.8,VERDE=0x19c45a;

/* ---------- trenes: formas sencillas, cada una en una sola malla con sus colores ---------- */
const moldes=new Map();
function junta(l){let n=0;const partes=l.map(([g,c])=>{const q=g.index?g.toNonIndexed():g;if(q!==g)g.dispose();n+=q.attributes.position.count;return[q,new T.Color(c)]});
 const pos=new Float32Array(n*3),nor=new Float32Array(n*3),col=new Float32Array(n*3);let k=0;
 for(const[g,c]of partes){pos.set(g.attributes.position.array,k*3);nor.set(g.attributes.normal.array,k*3);for(let i=0;i<g.attributes.position.count;i++)c.toArray(col,(k+i)*3);k+=g.attributes.position.count;g.dispose()}
 const r=new T.BufferGeometry();r.setAttribute('position',new T.BufferAttribute(pos,3));r.setAttribute('normal',new T.BufferAttribute(nor,3));r.setAttribute('color',new T.BufferAttribute(col,3));return r}
// Un perfil (lado, altura) estirado a lo largo.
function barra(L,pts){const s=new T.Shape();pts.forEach(([a,h],i)=>i?s.lineTo(a,h):s.moveTo(a,h));return new T.ExtrudeGeometry(s,{depth:L,bevelEnabled:false}).translate(0,0,-L/2).rotateY(Math.PI/2)}
const techado=(m,h0,h1,b)=>{const p=[[-m,h0],[m,h0],[m,h1]];for(let i=1;i<8;i++){const a=Math.PI*i/8;p.push([m*Math.cos(a),h1+b*Math.sin(a)])}p.push([-m,h1]);return p};
function molde(f,L){
 const clave=JSON.stringify([f,L]);if(moldes.has(clave))return moldes.get(clave);
 const l=[],caja=(a,h,w,c,x=0,y=0,z=0)=>l.push([new T.BoxGeometry(a,h,w).translate(x,y+h/2,z),c]),c=f.c,techo=f.techo||'#8f9496',bajo=f.bajo||'#26282a',vidrio='#1c2c36';
 const maquina=f.t==='diesel'||f.t==='electrica',eje=L*(L>100?.34:.3);
 for(const s of[-1,1]){const b=L>70?(maquina?24:17):0;for(const e of b?[-b/2,b/2]:[0])for(const z of[-4.6,4.6])l.push([new T.CylinderGeometry(2.9,2.9,1.2,14).rotateX(Math.PI/2).translate(s*eje+e,2.9,z),'#3a3c3e']);if(b)caja(b+6,3.4,11.5,'#1e2022',s*eje,2.4)}
 caja(L-1,2.6,f.t==='plataforma'?16:14.5,bajo,0,5.6);
 for(const s of[-1,1])caja(1.6,1.8,3,'#1b1c1e',s*(L/2+.4),3.6);           // enganches
 if(maquina){const m=8.8,p=techado(m,7,19,3.4);l.push([barra(L-3,p),c]);
  caja(L*.55,4,13,'#26292b',0,3.4);
  caja(L-14,1,11,techo,0,22);
  if(f.franja)for(const h of[10,17.2])caja(L-2.7,1.1,2*m+.35,f.franja,0,h);
  if(f.morro)for(const s of[-1,1])l.push([barra(L*.1,techado(m+.18,7,19,3.5)).translate(s*(L/2-1.4-L*.05),0,0),f.morro]);
  for(const s of[-1,1]){caja(.5,4.4,13.4,vidrio,s*(L/2-1.35),14.6);caja(5,3.8,2*m+.5,vidrio,s*(L/2-8),14.8);for(const z of[-5.6,5.6])caja(.6,1.5,1.7,'#fff6d2',s*(L/2-1.3),9.4,z)}
  if(f.t==='diesel')for(const x of[-.16,0,.16])caja(L*.09,1.2,8,'#54585b',x*L,22.6);
  else for(const s of[-1,1]){const x=s*L*.28;caja(13,.7,.9,'#5d6266',x,23.2,-4);caja(13,.7,.9,'#5d6266',x,23.2,4);caja(.8,.8,13,'#7a2f28',x,s>0?29:24.6);if(s>0)for(const z of[-3,3])l.push([new T.BoxGeometry(.6,7,.6).rotateZ(.5).translate(x+1.7,26.4,z),'#5d6266'])}
 }else if(f.t==='coche'){const m=8.9;l.push([barra(L-2,[[-m,7],[m,7],[m,20],[-m,20]]),c],[barra(L-2,techado(m,20,20.01,4)),techo]);
  const n=Math.max(3,Math.round((L-26)/12)),d=(L-26)/n;for(let i=0;i<n;i++)caja(d*.66,4.6,2*m+.3,vidrio,-(L-26)/2+d*(i+.5),13);
  if(f.franja)caja(L-24,.8,2*m+.3,f.franja,0,18.6);for(const s of[-1,1])caja(5,10.5,2*m+.25,'#232b26',s*(L/2-6),7.6);
 }else if(f.t==='cerrado'){const m=8.4;l.push([barra(L-3,[[-m,8],[m,8],[m,19],[-m,19]]),c],[barra(L-2,techado(m+.3,19,19.01,3.2)),techo]);caja(L*.24,10,2*m+.5,c,0,8.6);for(const s of[-1,1])for(const z of[-1,1])caja(.7,11,.5,'#2b2422',s*L*.3,8,z*(m+.1));
 }else if(f.t==='lona'){l.push([barra(L-7,techado(8.7,8,16,7)),c]);for(const s of[-1,1])l.push([barra(1.4,techado(8.9,7,16.2,7)).translate(s*(L/2-3.4),0,0),f.bajo?c:'#2a2c2e']);for(let x=-2;x<3;x++)l.push([barra(.6,techado(8.85,8,16,7.15)).translate(x*(L-9)/5,0,0),c]);
 }else if(f.t==='cisterna'){const r=7.4;l.push([new T.CylinderGeometry(r,r,L-9,28).rotateZ(Math.PI/2).translate(0,9+r,0),c]);for(const s of[-1,1])l.push([new T.CylinderGeometry(r*.8,r,1.6,28).rotateZ(-s*Math.PI/2).translate(s*(L/2-3.7),9+r,0),c]);caja(L*.6,.5,4,'#55595c',0,9+2*r+.2);l.push([new T.CylinderGeometry(2,2,2,14).translate(0,9+2*r+.8,0),c]);for(const s of[-1,1])caja(3,4,10,bajo,s*L*.3,7);
 }else if(f.t==='tolva'){l.push([barra(L-9,[[-3.6,8],[3.6,8],[8.6,14.5],[8.6,20.5],[-8.6,20.5],[-8.6,14.5]]),c]);caja(L-11,.3,14.6,'#1f1c1a',0,20.4);for(const s of[-1,1])caja(.9,12,12,c,s*(L/2-3),8);for(let i=-1;i<2;i++)caja(1,6,17.7,c,i*(L-12)/3,14.5);
 }else{caja(L-2,1.2,17,c,0,8);const n=Math.max(4,Math.round(L/10));for(let i=0;i<n;i++)for(const z of[-8.2,8.2])caja(.7,9,.7,c,-(L-6)/2+(L-6)*i/(n-1),9,z)}
 const g=junta(l);moldes.set(clave,g);return g}

/* ---------- la vista ---------- */
export function crea(lienzo,{toca,cambia}={}){
 const r=new T.WebGLRenderer({canvas:lienzo,antialias:true,powerPreference:'high-performance'}),esc=new T.Scene,cam=new T.PerspectiveCamera(42,1,4,20000);
 r.outputColorSpace=T.SRGBColorSpace;r.shadowMap.enabled=true;r.shadowMap.type=T.PCFShadowMap;
 const ctl=new T.OrbitControls(cam,lienzo);ctl.maxPolarAngle=Math.PI/2-.03;ctl.minDistance=60;ctl.zoomToCursor=true;
 const cielo=new T.HemisphereLight(0xffffff,0x8a7f6c,1.5),sol=new T.DirectionalLight(0xfff3df,2.6);sol.castShadow=true;sol.shadow.mapSize.set(2048,2048);sol.shadow.bias=-.0004;sol.shadow.normalBias=1.2;esc.add(cielo,sol,sol.target);
 const mat=(c,o={})=>new T.MeshStandardMaterial({color:c,roughness:.9,metalness:0,...o});
 const ruido=(a,b,n=64)=>{const c=document.createElement('canvas');c.width=c.height=n;const g=c.getContext('2d'),d=g.createImageData(n,n);let s=7;for(let i=0;i<n*n;i++){s=s*48271%2147483647;const v=a+s%(b-a);d.data.set([v,v,v,255],i*4)}g.putImageData(d,0,0);const t=new T.CanvasTexture(c);t.wrapS=t.wrapT=T.RepeatWrapping;t.colorSpace=T.SRGBColorSpace;return t};
 const M={balasto:mat(0xb9ad99,{map:ruido(140,255)}),carriles:mat(0xc4c2bd,{metalness:.55,roughness:.35}),losa:mat(0x9d9a93),traviesa:mat(0x453a31),tablero:mat(0xc9ad83),pilar:mat(0xa8a49b),foso:mat(0x8e8c86,{side:T.DoubleSide}),puente:mat(0x4d5459),tope:mat(0xb3261e),puesto:new T.MeshBasicMaterial({color:VERDE}),tren:new T.MeshStandardMaterial({vertexColors:true,roughness:.55,metalness:.08})};
 let maqueta=new T.Group,giros=new Map,ramas=null,coches=new Map,piezas=[],tabla={ancho:1200,alto:600},caja=new T.Box3,visto=false,modo=null,cabeza=null,turno=0,lentos=0,ultimo=0,vivo=false;
 const flota=new T.Group;esc.add(maqueta,flota);

 const mundo=(p,[u,v])=>{const c=Math.cos(p[2]*RAD),s=Math.sin(p[2]*RAD);return[p[0]+c*u-s*v,p[1]+s*u+c*v]};
 const malla=(g,m,donde=maqueta,sombra=true)=>{const o=new T.Mesh(g,m);o.castShadow=o.receiveShadow=sombra;donde.add(o);return o};
 function deMalla({pos,nor,idx},m,uv){if(!idx.length)return;const g=new T.BufferGeometry;g.setAttribute('position',new T.BufferAttribute(pos,3));g.setAttribute('normal',new T.BufferAttribute(nor,3));g.setIndex(new T.BufferAttribute(idx,1));
  if(uv){const u=new Float32Array(pos.length/3*2);for(let i=0;i<u.length/2;i++){u[2*i]=pos[3*i]/uv;u[2*i+1]=pos[3*i+2]/uv}g.setAttribute('uv',new T.BufferAttribute(u,2))}return malla(g,m)}
 function limpia(g){g.traverse(o=>{if(o.isInstancedMesh)o.dispose();o.geometry?.dispose()});g.clear()}

 function tablero(){const{ancho:A,alto:B}=tabla,s=new T.Shape;s.moveTo(0,0);s.lineTo(A,0);s.lineTo(A,-B);s.lineTo(0,-B);
  // La placa giratoria va hundida: se le abre su hueco, si cae entera dentro del tablero.
  for(const p of piezas)if(p.t==='p'&&p.z[0]<9){const[x,y]=mundo(p.p,[p.R,0]),R=p.foso;if(x>R+2&&y>R+2&&x<A-R-2&&y<B-R-2){const h=new T.Path;h.absarc(x,-y,R,0,Math.PI*2);s.holes.push(h)}}
  const bajo=piezas.some(p=>Math.min(...p.z)<-.5);M.tablero.transparent=bajo;M.tablero.opacity=bajo?.35:1;M.tablero.depthWrite=!bajo;M.tablero.needsUpdate=true;
  malla(new T.ExtrudeGeometry(s,{depth:18,bevelEnabled:false,curveSegments:48}).rotateX(-Math.PI/2).translate(0,-18.05,0),M.tablero)}

 function placa(p,i){const[x,y]=mundo(p.p,[p.R,0]),z=p.z[0],R=p.foso,g=new T.Group;g.position.set(x,z,y);maqueta.add(g);
  malla(new T.CylinderGeometry(R,R,13,72,1,true).translate(0,-3.5,0),M.foso,g);malla(new T.CircleGeometry(R,72).rotateX(-Math.PI/2).translate(0,-9.8,0),M.foso,g);malla(new T.RingGeometry(R,p.R,72).rotateX(-Math.PI/2).translate(0,.12,0),M.foso,g,false).receiveShadow=true;
  const b=new T.Group;g.add(b);const caja=(a,h,w,m,X=0,Y=0,Z=0)=>malla(new T.BoxGeometry(a,h,w).translate(X,Y+h/2,Z),m,b),L=2*R-1.5;
  caja(L,5,22,M.puente,0,-2);for(const s of[-1,1]){caja(L,2,.9,M.carriles,0,3.8,s*4.85);caja(L,4.5,.8,M.puente,0,3,s*11)}caja(L,.8,15,M.traviesa,0,3);caja(18,15,11,M.pilar,R*.55,0,-17);caja(21,1.6,14,M.tope,R*.55,15,-17);
  giros.set(i,{b,a:-p.p[2]*RAD,N:p.N})}

 // Lo puesto en verde: una cinta entre los carriles.
 function cinta(l){const v=[];for(const{p,pts,z0,z1,largo}of l){const q=pts.map(u=>mundo(p,u));let s=0;const lado=k=>{const a=q[Math.max(0,k-1)],b=q[Math.min(q.length-1,k+1)],d=Math.hypot(b[0]-a[0],b[1]-a[1])||1;return[-(b[1]-a[1])/d*1.7,(b[0]-a[0])/d*1.7]};
   for(let k=1;k<q.length;k++){const d=Math.hypot(q[k][0]-q[k-1][0],q[k][1]-q[k-1][1]),h=t=>z0+(z1-z0)*t/(largo||1)+4.5,[a,b]=[lado(k-1),lado(k)],A=[q[k-1][0]+a[0],h(s),q[k-1][1]+a[1]],B=[q[k-1][0]-a[0],h(s),q[k-1][1]-a[1]];s+=d;const C=[q[k][0]+b[0],h(s),q[k][1]+b[1]],E=[q[k][0]-b[0],h(s),q[k][1]-b[1]];v.push(...A,...C,...B,...B,...C,...E)}}
  const g=new T.BufferGeometry;g.setAttribute('position',new T.Float32BufferAttribute(v,3));return g}

 const api={
  // El dibujo entero. Cada pieza: {t,p,f,z,w,R,foso,N}, como la quiere Malla.
  dibuja(l,t){piezas=l;tabla=t;limpia(maqueta);giros.clear();ramas=null;
   const m=Malla.crea(l);deMalla(m.balasto,M.balasto,30);deMalla(m.carriles,M.carriles);deMalla(m.losa,M.losa);
   if(m.traviesas.length){const o=new T.Object3D,im=new T.InstancedMesh(new T.BoxGeometry(2.6,.8,15.5),M.traviesa,m.traviesas.length);o.rotation.order='YZX';m.traviesas.forEach(([x,y,z,a,pe],i)=>{o.position.set(x,y,z);o.rotation.set(0,-a,pe);o.updateMatrix();im.setMatrixAt(i,o.matrix)});im.receiveShadow=true;maqueta.add(im)}
   for(const q of Malla.pilares(l))malla(new T.CylinderGeometry(4,5,q.alto,16).translate(q.x,q.alto/2,q.y),M.pilar);
   l.forEach((p,i)=>{if(p.t==='p')placa(p,i);if(p.t==='b'){const u=p.f.rutas[0].pts.at(-1),[x,y]=mundo(p.p,u),g=new T.Group;g.position.set(x,p.z[0],y);g.rotation.y=-p.p[2]*RAD;maqueta.add(g);malla(new T.BoxGeometry(2.5,4,17).translate(-2,13,0),M.tope,g);for(const s of[-5,5])malla(new T.BoxGeometry(2,11,2).translate(-2,9,s),M.puente,g)}});
   tablero();caja.setFromObject(maqueta);const c=caja.getCenter(new T.Vector3),R=caja.getSize(new T.Vector3).length()/2+20;
   sol.target.position.copy(c);sol.position.copy(c).add(new T.Vector3(-.45,1,.35).normalize().multiplyScalar(R*2));Object.assign(sol.shadow.camera,{left:-R,right:R,top:R,bottom:-R,near:R*.5,far:R*3.5});sol.shadow.camera.updateProjectionMatrix();ctl.maxDistance=R*6;
   if(!visto){visto=true;api.encuadra()}pide()},
  // Desvíos: {i,rutas,giro}. Placa giratoria: su puente gira.
  agujas(l){if(ramas){ramas.geometry.dispose();ramas.removeFromParent()}const v=[];
   for(const{i,rutas,giro}of l){const p=piezas[i],g=giros.get(i);if(g){g.b.rotation.y=g.a-giro*2*Math.PI/g.N;continue}for(const q of rutas)v.push({p:p.p,pts:q.pts,largo:q.largo,z0:p.z[q.a],z1:p.z[q.b]??p.z[q.a]})}
   ramas=malla(cinta(v),M.puesto,maqueta,false);M.puesto.side=T.DoubleSide;pide()},
  // Trenes: [{id,coches:[{x,y,z,a,i,largo,forma}]}]. «i» es la inclinación en grados.
  trenes(l){const vivos=new Set;cabeza=null;
   for(const t of l)t.coches.forEach((c,k)=>{const id=t.id+'.'+k;vivos.add(id);let o=coches.get(id);const g=molde(c.forma,c.largo);if(!o||o.geometry!==g){o?.removeFromParent();o=malla(g,M.tren,flota);o.rotation.order='YZX';coches.set(id,o)}
    o.position.set(c.x,c.z+RUEDA,c.y);o.rotation.set(0,-c.a*RAD,c.i*RAD);if(modo&&t.id===modo.id&&!k)cabeza={o,c}});
   for(const[id,o]of coches)if(!vivos.has(id)){o.removeFromParent();coches.delete(id)}
   sigue();vivo=l.length>0;pide()},
  // null: libre. {id,cabina}: detrás de un tren o desde su cabina.
  camara(m){const antes=modo;modo=m;ctl.enabled=!m?.cabina;cam.fov=m?.cabina?62:42;cam.updateProjectionMatrix();if(antes?.cabina&&!m)api.encuadra();if(m&&!m.cabina)modo.nuevo=true;pide()},
  encuadra(arriba){if(modo&&!arriba&&!modo.cabina)return api.camara({...modo});const c=caja.getCenter(new T.Vector3),u=arriba?new T.Vector3(0,1,.0015):new T.Vector3(-.12,.72,.95).normalize(),{min:a,max:b}=caja,v=new T.Vector3;
   ctl.target.copy(c);let d=caja.getSize(v).length()*.4;   // se aleja hasta que cabe entero
   for(let k=0;k<120;k++,d*=1.03){cam.position.copy(c).addScaledVector(u,d);cam.lookAt(c);cam.updateMatrixWorld();let cabe=true;for(let e=0;e<8;e++){v.set(e&1?a.x:b.x,e&2?a.y:b.y,e&4?a.z:b.z).project(cam);if(v.z>1||Math.abs(v.x)>.95||Math.abs(v.y)>.93)cabe=false}if(cabe)break}
   ctl.update();pide()},
  acerca(k){if(modo?.cabina)return;const d=cam.position.clone().sub(ctl.target),n=Math.min(ctl.maxDistance,Math.max(ctl.minDistance,d.length()*k));cam.position.copy(ctl.target).add(d.setLength(n));ctl.update();pide()},
  tema(oscuro){esc.background=new T.Color(oscuro?0x171a1e:0xe6ecec);cielo.intensity=oscuro?.75:1.5;sol.intensity=oscuro?1.7:2.6;pide()},
  // Dónde cae en pantalla un punto del plano; para probar los toques.
  enPantalla(x,y,z=0){cam.updateMatrixWorld();const v=new T.Vector3(x,z,y).project(cam),c=lienzo.getBoundingClientRect();return[c.left+(v.x+1)/2*c.width,c.top+(1-v.y)/2*c.height,v.z]},
  mide,pide,datos:()=>({...r.info.memory,...r.info.render,sombras:r.shadowMap.enabled,modo,camara:cam.position.toArray()}),
  apaga(){vivo=false;visto=false;cancelAnimationFrame(turno);turno=0;ojo.disconnect();ctl.dispose();limpia(maqueta);flota.clear();coches.clear();for(const g of moldes.values())g.dispose();moldes.clear();for(const m of Object.values(M)){m.map?.dispose();m.dispose()}sol.shadow.dispose?.();r.dispose()}
 };
 const pa=new T.Vector3;
 function sigue(){if(!modo||!cabeza)return;const{c}=cabeza,a=c.a*RAD,dx=Math.cos(a),dz=Math.sin(a),y=c.z+RUEDA;
  if(modo.cabina){const f=c.largo/2+3;cam.position.set(c.x+dx*f,y+17+Math.sin(c.i*RAD)*f,c.y+dz*f);cam.lookAt(c.x+dx*(f+200),y+7+Math.tan(c.i*RAD)*200,c.y+dz*(f+200));return}
  pa.set(c.x,y+12,c.y);if(modo.nuevo){modo.nuevo=false;ctl.target.copy(pa);cam.position.set(pa.x-dx*330-dz*170,pa.y+190,pa.z-dz*330+dx*170)}else{cam.position.add(pa).sub(ctl.target);ctl.target.copy(pa)}
  ctl.update()}
 function pide(){turno||=requestAnimationFrame(pinta)}
 function pinta(t){turno=0;if(!lienzo.clientWidth)return;r.render(esc,cam);
  // Si con los trenes en marcha va a saltos, primero menos puntos y luego sin sombras.
  const d=t-ultimo;ultimo=t;if(vivo&&d<400){lentos=d>45?lentos+1:Math.max(0,lentos-1);if(lentos>45){lentos=0;if(r.getPixelRatio()>1){r.setPixelRatio(1);mide()}else if(r.shadowMap.enabled){r.shadowMap.enabled=false;for(const m of Object.values(M))m.needsUpdate=true}}}}
 function mide(){const w=lienzo.clientWidth,h=lienzo.clientHeight;if(!w||!h)return;r.setSize(w,h,false);cam.aspect=w/h;cam.updateProjectionMatrix();pide()}
 r.setPixelRatio(Math.min(2,devicePixelRatio||1));ctl.addEventListener('change',pide);const ojo=new ResizeObserver(mide);ojo.observe(lienzo);mide();
 lienzo.addEventListener('webglcontextlost',e=>{e.preventDefault();cambia?.('perdido')});

 // Un toque sin arrastrar: la vía más cercana en pantalla, a menos de un dedo.
 let baja=null;lienzo.addEventListener('pointerdown',e=>{baja=baja?null:e.isPrimary?[e.clientX,e.clientY]:null});
 lienzo.addEventListener('pointerup',e=>{const b=baja;baja=null;if(!b||!toca||Math.hypot(e.clientX-b[0],e.clientY-b[1])>8)return;toca((vale)=>busca(e.clientX,e.clientY,vale))});
 lienzo.addEventListener('pointercancel',()=>{baja=null});
 function busca(cx,cy,vale){const c=lienzo.getBoundingClientRect(),v=new T.Vector3;let m=null;cam.updateMatrixWorld();
  piezas.forEach((p,i)=>{if(!vale(i))return;for(const q of p.f.rutas){let s=0;for(let k=1;k<q.pts.length;k++){const a=q.pts[k-1],b=q.pts[k],L=Math.hypot(b[0]-a[0],b[1]-a[1]),n=Math.max(1,Math.ceil(L/8));for(let j=0;j<=n;j++){const f=j/n,z=p.t==='p'?p.z[0]:p.z[q.a]+((p.z[q.b]??p.z[q.a])-p.z[q.a])*(s+L*f)/(q.largo||1),g=mundo(p.p,[a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f]);v.set(g[0],z+4,g[1]).project(cam);if(v.z>1)continue;
     const d=Math.hypot(c.left+(v.x+1)/2*c.width-cx,c.top+(1-v.y)/2*c.height-cy);if(d<26){const nota=d+v.z*40;if(!m||nota<m.nota)m={i,q:g,nota}}}s+=L}}});return m}
 return api}
