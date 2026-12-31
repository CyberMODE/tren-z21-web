const Circula=(()=>{"use strict";

const HUECO=4, EPS=1e-8, RAD=Math.PI/180;
const limita=(x,a,b)=>Math.max(a,Math.min(b,x));

function crea(piezas,uniones){
  const trenes=[], datos=new WeakMap();

  // Geometría en coordenadas de la maqueta.
  const vias=piezas.map(({t,p,f,z},i)=>{
    const c=Math.cos(p[2]*RAD), h=Math.sin(p[2]*RAD);
    const transforma=([u,v])=>[p[0]+c*u-h*v,p[1]+h*u+c*v];
    const entradas=f.puertos.map(()=>[]);
    const enlaces=f.puertos.map(()=>null);
    const rutas=f.rutas.map(({a,b,pts,largo},j)=>{
      const puntos=pts.map(transforma), dist=[0];
      let total=0;
      for(let k=1;k<puntos.length;k++){
        const u=puntos[k-1],v=puntos[k];
        total+=Math.hypot(v[0]-u[0],v[1]-u[1]);
        dist.push(total);
      }
      const L=Number.isFinite(largo)?largo:total;
      const za=z?.[a]??0, zb=b<0?za:(z?.[b]??za);
      const r={i,j,a,b,L,puntos,dist,total,za,zb};
      entradas[a].push(r);
      if(b>=0)entradas[b].push(r);
      return r;
    });
    const n=t==="d"||t==="p"?rutas.length:
      t==="x"&&entradas.some(e=>e.length>1)?2:1;
    return {t,rutas,entradas,enlaces,n,pos:0};
  });

  for(const [i,a,j,b] of uniones){
    vias[i].enlaces[a]=[j,b];
    vias[j].enlaces[b]=[i,a];
  }

  function punto(r,s){
    const {L,puntos,dist,total,za,zb}=r;
    const f=L>0?limita(s/L,0,1):0;
    const q=f*total, z=za+(zb-za)*f;
    if(puntos.length===1||total<EPS)
      return [puntos[0][0],puntos[0][1],z];
    let a=0,b=puntos.length-1;
    while(b-a>1){
      const k=(a+b)>>1;
      if(dist[k]<=q)a=k;
      else b=k;
    }
    const u=puntos[a],v=puntos[b];
    const w=dist[b]-dist[a];
    const t=w>0?(q-dist[a])/w:0;
    return [u[0]+(v[0]-u[0])*t,u[1]+(v[1]-u[1])*t,z];
  }

  // Los segmentos se guardan desde la cola hasta el frente de marcha.
  const segmento=(r,d,s)=>({r,d,a:s,b:s});
  const longitud=g=>(g.b-g.a)*g.d;
  const extremo=g=>g.d===1?g.r.L:0;
  const disponible=g=>(extremo(g)-g.b)*g.d;
  const ultimo=l=>l[l.length-1];

  function giraLista(l){
    l.reverse();
    for(const g of l){
      const a=g.a;
      g.a=g.b;
      g.b=a;
      g.d=-g.d;
    }
  }

  function siguiente(g,cambios){
    const r=g.r, k=g.d===1?r.b:r.a;
    const origen=vias[r.i];
    if(origen.t==="p"&&origen.pos!==r.j)return "puente";
    const enlace=k<0?null:origen.enlaces[k];
    if(!enlace)return "fin";

    const [i,puerto]=enlace, v=vias[i];
    const opciones=v.entradas[puerto];
    const pos=cambios?.get(i)??v.pos;
    let ruta;
    if(v.t==="p"){
      ruta=v.rutas[pos];
      if(!ruta||!opciones.includes(ruta))return "puente";
    }else if(opciones.length===1){
      ruta=opciones[0];
    }else if(v.t==="d"){
      ruta=opciones.find(r=>r.j===pos)??opciones[0];
    }else{
      ruta=opciones[pos]??opciones[0];
    }
    if(!ruta)return "fin";
    const d=ruta.a===puerto?1:-1;
    return segmento(ruta,d,d===1?0:ruta.L);
  }

  function selecciona(r,cambios){
    if(vias[r.i].t!=="d")return;
    if(cambios)cambios.set(r.i,r.j);
    else vias[r.i].pos=r.j;
  }

  // Extiende el frente sin recortar aún la cola.
  function extiende(l,cuanto,cambios,colocando=false){
    let hecho=0, vacios=0;
    while(cuanto>EPS){
      let g=ultimo(l);
      const libre=disponible(g);
      if(libre<=EPS){
        g.b=extremo(g);
        const sig=siguiente(g,cambios);
        if(typeof sig==="string")return {hecho,motivo:sig};
        if(++vacios>vias.length*2+8)return {hecho,motivo:"fin"};
        g=sig;
        l.push(g);
      }
      const d=Math.min(cuanto,disponible(g));
      if(d<=EPS)continue;
      vacios=0;
      const fin=g.b+g.d*d;

      if(colocando){
        const a=Math.min(g.b,fin),b=Math.max(g.b,fin);
        for(let k=0;k<l.length-1;k++){
          const otro=l[k];
          if(otro.r!==g.r)continue;
          if(Math.min(b,Math.max(otro.a,otro.b))-
             Math.max(a,Math.min(otro.a,otro.b))>EPS)
            return {hecho,motivo:"tren"};
        }
        if(vias[g.r.i].t==="d"&&cambios.has(g.r.i)&&
           cambios.get(g.r.i)!==g.r.j)return {hecho,motivo:"tren"};
      }

      selecciona(g.r,cambios);
      g.b=fin;
      cuanto-=d;
      hecho+=d;
    }
    return {hecho,motivo:""};
  }

  function recorta(l,d){
    while(l.length&&d>EPS){
      const g=l[0], n=longitud(g);
      if(n<=d+EPS&&l.length>1){
        l.shift();
        d=Math.max(0,d-n);
      }else{
        g.a+=g.d*Math.min(d,n);
        break;
      }
    }
    while(l.length>1&&longitud(l[0])<=EPS)l.shift();
  }

  function limpia(l){
    while(l.length>1&&longitud(l[0])<=EPS)l.shift();
    while(l.length>1&&longitud(ultimo(l))<=EPS)l.pop();
  }

  // Distancia medida desde el frente de marcha hacia la cola.
  function desdeFrente(e,d){
    const l=e.l;
    d=limita(d,0,e.L);
    for(let k=l.length-1;k>=0;k--){
      const g=l[k],n=longitud(g);
      if(d<=n+EPS||k===0)
        return punto(g.r,g.b-g.d*limita(d,0,n));
      d-=n;
    }
  }

  function desdeMorro(e,d){
    return desdeFrente(e,e.invertido?e.L-d:d);
  }

  // Polilínea de ocupación, con distancias desde el frente y límites espaciales.
  function muestra(e){
    if(e.muestra)return e.muestra;
    const puntos=[],dist=[];
    let xmin=Infinity,ymin=Infinity,zmin=Infinity;
    let xmax=-Infinity,ymax=-Infinity,zmax=-Infinity;
    let acumulado=0;
    function agrega(p,d){
      const [x,y,z]=p;
      puntos.push(p);
      dist.push(d);
      xmin=Math.min(xmin,x); xmax=Math.max(xmax,x);
      ymin=Math.min(ymin,y); ymax=Math.max(ymax,y);
      zmin=Math.min(zmin,z); zmax=Math.max(zmax,z);
    }
    for(let k=e.l.length-1;k>=0;k--){
      const g=e.l[k],n=longitud(g);
      const pasos=Math.max(1,Math.ceil(n/7));
      const inicio=punto(g.r,g.b);
      const anterior=ultimo(puntos);
      if(!anterior||Math.abs(anterior[0]-inicio[0])>EPS||
         Math.abs(anterior[1]-inicio[1])>EPS||
         Math.abs(anterior[2]-inicio[2])>EPS)
        agrega(inicio,acumulado);
      for(let j=1;j<=pasos;j++){
        const d=n*j/pasos;
        agrega(punto(g.r,g.b-g.d*d),acumulado+d);
      }
      acumulado+=n;
    }
    return e.muestra={puntos,dist,xmin,xmax,ymin,ymax,zmin,zmax};
  }

  // Distancia horizontal mínima a la parte de la línea a altura compatible.
  function distancia2(p,m,desde=0,radio=Infinity){
    const [x,y,z]=p;
    if(x<m.xmin-radio||x>m.xmax+radio||
       y<m.ymin-radio||y>m.ymax+radio||
       z<=m.zmin-35||z>=m.zmax+35)return Infinity;

    const ps=m.puntos,ds=m.dist;
    let mejor=Infinity;
    for(let k=1;k<ps.length;k++){
      if(ds[k]<=desde&&desde>0)continue;
      const a=ps[k-1],b=ps[k];
      const dx=b[0]-a[0],dy=b[1]-a[1],dz=b[2]-a[2];
      let lo=0,hi=1;
      if(desde>ds[k-1]){
        const dd=ds[k]-ds[k-1];
        if(dd<=EPS)continue;
        lo=(desde-ds[k-1])/dd;
      }
      if(Math.abs(dz)<EPS){
        if(Math.abs(z-a[2])>=35)continue;
      }else{
        const u=(z-35-a[2])/dz,v=(z+35-a[2])/dz;
        lo=Math.max(lo,Math.min(u,v));
        hi=Math.min(hi,Math.max(u,v));
        if(hi<=lo)continue;
      }
      const xx=x-a[0],yy=y-a[1],den=dx*dx+dy*dy;
      const t=den>EPS?limita((xx*dx+yy*dy)/den,lo,hi):lo;
      const u=xx-dx*t,v=yy-dy*t;
      const d=u*u+v*v;
      if(d<mejor)mejor=d;
    }
    return mejor;
  }

  function seSolapan(a,b){
    if(a.xmax+5<b.xmin||b.xmax+5<a.xmin||
       a.ymax+5<b.ymin||b.ymax+5<a.ymin||
       a.zmax+35<=b.zmin||b.zmax+35<=a.zmin)return false;
    for(const p of a.puntos)if(distancia2(p,b,0,5)<25)return true;
    for(const p of b.puntos)if(distancia2(p,a,0,5)<25)return true;
    return false;
  }

  function pon({largos,pieza,ruta=0,s,sentido=1}){
    const v=vias[pieza],r=v?.rutas[ruta];
    if(!r||!Array.isArray(largos)||!largos.length||
       largos.some(x=>!Number.isFinite(x)||x<=0)||
       !Number.isFinite(s)||(sentido!==1&&sentido!==-1))return null;
    if(v.t==="p"&&v.pos!==ruta)return null;

    const L=largos.reduce((a,b)=>a+b,0)+HUECO*(largos.length-1);
    if(!Number.isFinite(L))return null;
    const cambios=new Map();
    const l=[segmento(r,-sentido,limita(s,0,r.L))];
    selecciona(r,cambios);

    const atras=extiende(l,L,cambios,true);
    if(atras.motivo==="tren")return null;
    giraLista(l);
    const falta=L-atras.hecho;
    if(falta>EPS){
      const delante=extiende(l,falta,cambios,true);
      if(delante.motivo||delante.hecho+EPS<falta)return null;
    }
    limpia(l);

    const e={l,L,invertido:false,recorrido:0,espera:0,muestra:null};
    const m=muestra(e);
    for(const t of trenes){
      if(seSolapan(m,muestra(datos.get(t))))return null;
    }

    const tren={pide:0,v:0,vuelve:false,motivo:"",largos:largos.slice()};
    for(const g of l)if(longitud(g)>EPS)selecciona(g.r);
    datos.set(tren,e);
    trenes.push(tren);
    return tren;
  }

  function quita(tren){
    const i=trenes.indexOf(tren);
    if(i<0)return;
    trenes.splice(i,1);
    datos.delete(tren);
  }

  function invierte(tren){
    const e=datos.get(tren);
    if(!e)return;
    giraLista(e.l);
    e.invertido=!e.invertido;
    e.muestra=null;
    e.espera=0;
    tren.v=0;
    tren.motivo="";
  }

  function ocupada(i){
    return trenes.some(t=>datos.get(t).l.some(g=>g.r.i===i&&longitud(g)>EPS));
  }

  function posiciones(i){
    return vias[i].n;
  }

  function posicion(i){
    return vias[i].pos;
  }

  function mueve(i,pos){
    const v=vias[i];
    if(!v||!Number.isInteger(pos)||pos<0||pos>=v.n)return false;
    if(pos===v.pos)return true;
    if(v.t!=="p"){
      if(ocupada(i))return false;
      v.pos=pos;
      return true;
    }

    const encima=[];
    for(const t of trenes){
      const e=datos.get(t);
      if(!e.l.some(g=>g.r.i===i))continue;
      if(t.v!==0||e.l.some(g=>g.r.i!==i))return false;
      encima.push(e);
    }

    // Al cruzar la media vuelta se intercambian los extremos del puente.
    const vuelta=Math.abs(pos-v.pos)>v.n/2;
    const nueva=v.rutas[pos];
    for(const e of encima){
      for(const g of e.l){
        const centro=g.r.L/2, nuevo=nueva.L/2;
        const signo=vuelta?-1:1;
        g.a=nuevo+signo*(g.a-centro);
        g.b=nuevo+signo*(g.b-centro);
        g.d*=signo;
        g.r=nueva;
      }
      e.muestra=null;
    }
    v.pos=pos;
    return true;
  }

  // Explora sin cambiar la posición de los desvíos.
  function delante(e,alcance){
    const g0=ultimo(e.l);
    let g={...g0},d=0,vacios=0;
    const puntos=[punto(g.r,g.b)],dist=[0];
    const cambios=new Map();
    let motivo="";
    while(d<alcance-EPS){
      const libre=disponible(g);
      if(libre<=EPS){
        const sig=siguiente(g,cambios);
        if(typeof sig==="string"){
          motivo=sig;
          break;
        }
        if(++vacios>vias.length*2+8){
          motivo="fin";
          break;
        }
        g=sig;
        selecciona(g.r,cambios);
        puntos.push(punto(g.r,g.b));
        dist.push(d);
        continue;
      }
      vacios=0;
      const paso=Math.min(4,alcance-d,libre);
      g.b+=g.d*paso;
      d+=paso;
      puntos.push(punto(g.r,g.b));
      dist.push(d);
    }
    if(!motivo&&disponible(g)<=EPS){
      const sig=siguiente(g,cambios);
      if(typeof sig==="string")motivo=sig;
    }
    return {puntos,dist,d,motivo};
  }

  function peligro(e,explora){
    const {puntos,dist}=explora;
    if(puntos.length<2)return false;
    const inicio=puntos[0];
    const radio=21+explora.d+2;
    for(const otro of trenes){
      const o=datos.get(otro),propio=o===e;
      if(propio&&e.L<=80)continue;
      const m=muestra(o);
      if(inicio[0]<m.xmin-radio||inicio[0]>m.xmax+radio||
         inicio[1]<m.ymin-radio||inicio[1]>m.ymax+radio)continue;

      const desde=propio?80:0;
      const actual=distancia2(inicio,m,desde,radio);
      let anterior=actual;
      for(let k=1;k<puntos.length;k++){
        const d=distancia2(puntos[k],m,desde,radio);
        if(d<441){
          if(actual>=441||d<actual-1e-6)return true;
          // Si ya están cerca, se permite salir de la zona de contacto.
          if(dist[k]>EPS&&d<anterior-1e-6&&anterior<441)return true;
        }
        anterior=d;
      }
    }
    return false;
  }

  function para(t,e,motivo){
    if(t.motivo!==motivo)e.espera=0;
    t.v=0;
    t.motivo=motivo;
  }

  function paso(t,h){
    const e=datos.get(t);
    if(t.motivo==="fin"&&t.v===0&&t.vuelve){
      e.espera+=h;
      if(e.espera+EPS<1.5)return;
      const resto=Math.max(0,e.espera-1.5);
      invierte(t);
      if(resto>EPS)paso(t,resto);
      return;
    }
    if(t.motivo!=="fin"||!t.vuelve)e.espera=0;

    const pide=Number.isFinite(t.pide)?Math.max(0,t.pide):0;
    const v0=Number.isFinite(t.v)?Math.max(0,t.v):0;
    const aceleracion=pide>=v0?120:-250;
    const tiempo=Math.min(h,Math.abs(pide-v0)/Math.abs(aceleracion));
    const v1=tiempo<h?pide:v0+aceleracion*tiempo;
    const dx=Math.max(0,(v0+v1)*tiempo/2+v1*(h-tiempo));

    if(dx<=EPS&&!t.motivo){
      t.v=Math.max(0,v1);
      return;
    }

    const exp=delante(e,Math.max(12,dx+8));
    if(exp.motivo&&exp.d<=EPS){
      para(t,e,exp.motivo);
      return;
    }

    if(peligro(e,exp)){
      para(t,e,"tren");
      return;
    }

    t.motivo="";
    t.v=Math.max(0,v1);
    e.espera=0;
    if(dx<=EPS)return;

    const d=Math.min(dx,exp.d);
    const avance=extiende(e.l,d);
    recorta(e.l,avance.hecho);
    limpia(e.l);
    e.recorrido+=avance.hecho;
    e.muestra=null;

    if(avance.motivo){
      para(t,e,avance.motivo);
    }else if(exp.motivo&&dx+EPS>=exp.d){
      para(t,e,exp.motivo);
    }
  }

  function avanza(dt){
    if(!Number.isFinite(dt)||dt<=0||!trenes.length)return;
    let vmax=0;
    for(const t of trenes){
      const v=Number.isFinite(t.v)?Math.max(0,t.v):0;
      vmax=Math.max(vmax,v+120*dt);
    }
    const n=Math.max(1,Math.ceil(vmax*dt/8));
    const h=dt/n;
    for(let k=0;k<n;k++){
      for(const t of trenes)paso(t,h);
    }
  }

  function coches(tren){
    const e=datos.get(tren);
    if(!e)return [];
    let d=0;
    return tren.largos.map(largo=>{
      const centro=d+largo/2;
      const a=desdeMorro(e,centro-.35*largo);
      const b=desdeMorro(e,centro+.35*largo);
      d+=largo+HUECO;
      return {
        x:(a[0]+b[0])/2,
        y:(a[1]+b[1])/2,
        a:Math.atan2(a[1]-b[1],a[0]-b[0])/RAD,
        z:(a[2]+b[2])/2,
        i:Math.atan2(a[2]-b[2],Math.hypot(a[0]-b[0],a[1]-b[1]))/RAD,
        largo
      };
    });
  }

  function camino(tren){
    const e=datos.get(tren);
    if(!e)return [];
    const ps=muestra(e).puntos.map(p=>p.slice());
    return e.invertido?ps.reverse():ps;
  }

  function lugar(tren){
    const e=datos.get(tren);
    if(!e)return null;
    const g=e.invertido?e.l[0]:ultimo(e.l);
    return {
      pieza:g.r.i,
      ruta:g.r.j,
      s:e.invertido?g.a:g.b,
      sentido:e.invertido?-g.d:g.d
    };
  }

  function recorrido(tren){
    return datos.get(tren)?.recorrido??0;
  }

  function tramos(){
    const resultado=[],visitada=new Uint8Array(vias.length);
    const normal=i=>!["d","x","p"].includes(vias[i].t);
    for(let i=0;i<vias.length;i++){
      if(visitada[i]||!normal(i))continue;
      // Se empieza por una punta, para que las piezas salgan en orden.
      let punta=i,viene=-1;
      for(let k=0;k<vias.length;k++){
        const sig=vias[punta].enlaces.find(x=>x&&normal(x[0])&&x[0]!==viene);
        if(!sig||sig[0]===i)break;
        viene=punta;
        punta=sig[0];
      }
      const pendientes=[punta],grupo=[];
      let largo=0,abierta=false;
      visitada[punta]=1;
      while(pendientes.length){
        const j=pendientes.pop(),v=vias[j];
        grupo.push(j);
        for(const r of v.rutas){
          largo+=r.L;
          if(r.b<0)abierta=true;
        }
        for(const enlace of v.enlaces){
          if(!enlace){
            abierta=true;
            continue;
          }
          const k=enlace[0];
          if(normal(k)&&!visitada[k]){
            visitada[k]=1;
            pendientes.push(k);
          }
        }
      }
      resultado.push({piezas:grupo,largo,abierta});
    }
    return resultado;
  }

  return {trenes,pon,quita,invierte,avanza,posiciones,posicion,mueve,
          ocupada,coches,camino,lugar,recorrido,tramos};
}

return {crea,HUECO};})(); if(typeof module!=="undefined")module.exports=Circula;
