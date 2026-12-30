const Niveles=(()=>{
  "use strict";
  const T=typeof Trazado!=="undefined"?Trazado:require("./trazado.js");
  const {abs,min,max:Max,round,floor,ceil,hypot,sin,cos,PI}=Math;
  const rad=PI/180,origen=[0,0,0],comp=T.componer;
  const suma=(a,f)=>a.reduce((n,x)=>n+f(x),0);
  const repetir=(s,n)=>Array.from({length:n},()=>s);

  // Resultado de sumar piezas: cada largo guarda solo el último paso, y la lista se monta al pedirla.
  class Suma{
    constructor(k,n,s,j,de){this[0]=k;this.n=n;this.s=s;this.j=j;this.de=de;}
    get 1(){
      if(!this.a){
        this.a=[];
        for(let q=this;q.de;q=q.de)for(let i=0;i<q.j;i++)this.a.push(q.s);
        this.a.reverse();
      }
      return this.a;
    }
    *[Symbol.iterator](){yield this[0];yield this[1];}
  }
  class Sumas{
    constructor(){this.m=new Map([[0,new Suma(0,0)]]);}
    get(k){return this.m.get(k)?.[1];}
    has(k){return this.m.has(k);}
    get size(){return this.m.size;}
    [Symbol.iterator](){return this.m.values();}
  }
  const largo=s=>s.t==="r"?s.L:s.t==="c"?s.R*abs(s.A)*rad:s.ramas[0][0];

  function busca(sistema,inventario,{ancho,alto},{ms=1500,semilla=1,max=6,margen=10,paso=50,cuesta=3.5}={},angulos){
    const reloj=typeof performance!=="undefined"?()=>performance.now():()=>Date.now();
    const inicio=reloj(),fin=inicio+Max(0,ms-8),tiempo=()=>reloj()<fin;
    let estado=(semilla>>>0)||0x9e3779b9;
    function azar(){
      estado^=estado<<13;
      estado^=estado>>>17;
      estado^=estado<<5;
      return (estado>>>0)/4294967296;
    }
    const borde=sistema.ancho/2+margen,W=ancho-2*borde,H=alto-2*borde;
    const mayor=Max(W,H),menor=min(W,H);
    const stock=Object.create(null),formas=new Map(),resultados=new Map();
    const catalogo=sistema.piezas.filter(s=>
      ["r","c","d"].includes(s.t)&&!(s.t==="r"&&/ajustable/i.test(s.n||"")));
    for(const s of catalogo)stock[s.r]=Max(0,floor(+inventario[s.r]||0));
    const hay=catalogo.filter(s=>stock[s.r]);
    const rectas=hay.filter(s=>s.t==="r"&&s.L>0).sort((a,b)=>!!a.n-!!b.n||b.L-a.L);
    const curvas=hay.filter(s=>s.t==="c"&&s.R>0&&s.A>0).sort((a,b)=>a.R-b.R||b.A-a.A);
    const desvios=hay.filter(s=>s.t==="d"&&s.ramas.length>=2&&
      abs(s.ramas[0][1])<1e-8&&abs(s.ramas[0][2])<1e-8&&s.ramas[0][0]>0);
    const nada=motivo=>({propuestas:[],falta:{motivo}});
    if(!rectas.length&&!curvas.length)return nada("vacio");
    if(!curvas.length||!(cuesta>0)||!(paso>0)||!tiempo())return nada("piezas");
    const subida=paso*100/cuesta;
    const disponible=suma(rectas.concat(curvas),s=>stock[s.r]*largo(s));
    if(disponible<subida-1e-7||(!desvios.length&&disponible<2*subida-1e-7))
      return nada("piezas");
    // Pasar por encima de sí mismo pide vuelta y media de curvas.
    if(suma(curvas,s=>stock[s.r]*s.A)<540-1e-6)return nada("giros");

    function forma(s,e=false){
      const k=s.r+"|"+e;
      if(!formas.has(k))formas.set(k,T.forma(s,{espejo:e}));
      return formas.get(k);
    }
    function quitar(base,...listas){
      const c={...base};
      for(const lista of listas)for(const x of lista){
        const r=(x.s||x).r;
        if(!c[r])return null;
        c[r]--;
      }
      return c;
    }
    function pieza(s,p,e=false,z=0,pe=0){
      const f=forma(s,e);
      return {s,p,e,f,z:f.puertos.map((_,i)=>z+(i&&s.t!=="d"?f.rutas[0].largo*pe/100:0)),pe};
    }
    function tramo(l,p,serie,z=0,pe=0,ajuste=0){
      for(const x of serie){
        const s=x.s||x,e=s.t==="c"&&!!x.e,f=forma(s,e);
        const q=pieza(s,T.colocar(f,0,p),e,z,s.t==="d"?0:pe);
        l.push(q);
        p=comp(q.p,f.puertos[1]);
        z=q.z[1];
        if(ajuste)p=comp(p,[ajuste,0,0]);
      }
      return p;
    }
    const longitud=a=>suma(a,x=>largo(x.s||x));
    const espejo=a=>a.map(s=>({s,e:true}));
    function perfil(l,desde,hasta,z0,z1){
      let L=0;
      for(let i=desde;i<hasta;i++)if(l[i].s.t!=="d")L+=l[i].f.rutas[0].largo;
      if(!L&&z0!==z1)return false;
      const pe=L?(z1-z0)*100/L:0;
      if(abs(pe)>cuesta+1e-8)return false;
      let z=z0;
      for(let i=desde;i<hasta;i++){
        const q=l[i];
        q.pe=q.s.t==="d"?0:pe;
        const h=q.f.rutas[0].largo*q.pe/100;
        q.z=q.f.puertos.map((_,j)=>Max(0,z+(j?h:0)));
        z+=h;
      }
      return true;
    }

    // Sumas acotadas con reconstrucción de las referencias.
    function sumas(tipos,c,tope,medida=largo,cap=4500){
      const M=round(tope*100),tabla=new Sumas(),T1=tabla.m;
      for(const s of tipos){
        const v=round(medida(s)*100);
        if(!c[s.r]||v<=0)continue;
        const prev=[...T1.values()],n=min(c[s.r],floor(M/v));
        for(const a of prev){
          const k=a[0];
          for(let j=1;j<=n&&k+j*v<=M;j++){
            const h=k+j*v,b=T1.get(h);
            if(!b||a.n+j<b.n&&!s.n)T1.set(h,new Suma(h,a.n+j,s,j,a));
          }
          if(T1.size>=cap||!tiempo())break;
        }
        if(T1.size>=cap||!tiempo())break;
      }
      return tabla;
    }
    function buscar(tabla,L,tol=.01){
      const k=round(L*100);
      for(let i=0;i<=round(tol*100);i++){
        const a=tabla.get(k+i)||tabla.get(k-i);
        if(a)return a;
      }
      return null;
    }
    const dividir=(c,n)=>Object.fromEntries(rectas.map(s=>[s.r,floor(c[s.r]/n)]));
    const limite=Max(1800,mayor+250,subida+500);
    const tabla=sumas(rectas,stock,limite);
    const lineas=[...tabla].map(([k,a])=>({L:k/100,a})).sort((a,b)=>a.L-b.L);
    const pares=[...sumas(rectas,dividir(stock,2),limite)]
      .map(([k,a])=>({L:k/100,a})).sort((a,b)=>a.L-b.L);
    const cuartos=[...sumas(rectas,dividir(stock,4),limite)]
      .map(([k,a])=>({L:k/100,a})).sort((a,b)=>a.L-b.L);

    function cercanas(lista,L,n=5,abajo=-Infinity,arriba=Infinity){
      let i=0,j=lista.length;
      while(i<j){
        const m=(i+j)>>1;
        if(lista[m].L<L)i=m+1;else j=m;
      }
      let a=i-1,b=i;
      const r=[];
      while(r.length<n&&(a>=0||b<lista.length)){
        const q=a>=0&&(b>=lista.length||L-lista[a].L<=lista[b].L-L)?lista[a--]:lista[b++];
        if(q.L>=abajo-1e-7&&q.L<=arriba+1e-7)r.push(q);
        if((a<0||lista[a].L<abajo)&&(b>=lista.length||lista[b].L>arriba))break;
      }
      return r;
    }
    function muestra(lista,objetivos,n=2,lo=0,hi=Infinity){
      const r=[],vistos=new Set();
      for(const L of objetivos)for(const q of cercanas(lista,L,n,lo,hi)){
        if(!vistos.has(q.L)){vistos.add(q.L);r.push(q);}
      }
      return r;
    }
    function recta(c,L,tol=.01){
      const a=buscar(tabla,L,tol);
      if(a&&quitar(c,a))return a;
      if(L<0||!tiempo())return null;
      return buscar(sumas(rectas,c,L+tol, largo,1800),L,tol);
    }

    const radios=[...new Set(curvas.map(s=>s.R))];
    const grupos=new Map(radios.map(R=>[R,curvas.filter(s=>s.R===R)]));
    const arcosCache=new Map();
    function arcos(R,A,c=stock){
      const tipos=grupos.get(R);
      if(!tipos)return null;
      const k=R+"/"+A+"/"+tipos.map(s=>min(c[s.r]||0,ceil(A/s.A))).join(",");
      if(arcosCache.has(k))return arcosCache.get(k);
      const a=sumas(tipos,c,A+.001,s=>s.A,500).get(round(A*100))||null;
      arcosCache.set(k,a);
      return a;
    }
    function sectores(R,A,n,c=stock){
      const r=[];
      for(let i=0;i<n;i++){
        const a=arcos(R,A,c);
        if(!a)return null;
        r.push(a);
        c=quitar(c,a);
      }
      return r;
    }
    const cuartosCurva=radios.filter(R=>arcos(R,90));
    const medios=radios.filter(R=>arcos(R,180));
    let espacio=null;

    // Distancia mínima entre dos segmentos en planta.
    function distancia2(a,b,c,d){
      const x=b[0]-a[0],y=b[1]-a[1],u=d[0]-c[0],v=d[1]-c[1];
      const X=c[0]-a[0],Y=c[1]-a[1],det=x*v-y*u;
      if(abs(det)>1e-10){
        const t=(X*v-Y*u)/det,w=(X*y-Y*x)/det;
        if(t>=0&&t<=1&&w>=0&&w<=1)return 0;
      }
      function punto(p,q,dx,dy){
        const h=dx*dx+dy*dy;
        const t=h?Max(0,min(1,((p[0]-q[0])*dx+(p[1]-q[1])*dy)/h)):0;
        return (p[0]-q[0]-t*dx)**2+(p[1]-q[1]-t*dy)**2;
      }
      return min(punto(a,c,u,v),punto(b,c,u,v),punto(c,a,x,y),punto(d,a,x,y));
    }
    function geometria(l){
      const pts=[],cajas=[];
      for(const q of l){
        const seg=[];
        let x=Infinity,y=Infinity,u=-Infinity,v=-Infinity;
        for(const r of q.f.rutas){
          let s=0,p=null;
          for(let j=0;j<r.pts.length;j++){
            const a=r.pts[j];
            if(j)s+=hypot(a[0]-r.pts[j-1][0],a[1]-r.pts[j-1][1]);
            const w=comp(q.p,[a[0],a[1],0]);
            w[2]=q.z[0]+s*q.pe/100;
            pts.push(w);
            x=min(x,w[0]);y=min(y,w[1]);u=Max(u,w[0]);v=Max(v,w[1]);
            if(p){
              const n=Max(1,ceil(hypot(w[0]-p[0],w[1]-p[1])/12));
              let b=p;
              for(let k=1;k<=n;k++){
                const t=k/n;
                const d=k===n?w:[p[0]+(w[0]-p[0])*t,p[1]+(w[1]-p[1])*t,p[2]+(w[2]-p[2])*t];
                seg.push({a:b,b:d,x:min(b[0],d[0]),y:min(b[1],d[1]),
                  u:Max(b[0],d[0]),v:Max(b[1],d[1]),lo:min(b[2],d[2]),hi:Max(b[2],d[2])});
                b=d;
              }
            }
            p=w;
          }
        }
        cajas.push({x,y,u,v,seg});
      }
      return {pts,cajas};
    }
    function caja(pts,a){
      const c=cos(a*rad),s=sin(a*rad);
      let x=Infinity,y=Infinity,u=-Infinity,v=-Infinity;
      for(const p of pts){
        const X=c*p[0]-s*p[1],Y=s*p[0]+c*p[1];
        x=min(x,X);y=min(y,Y);u=Max(u,X);v=Max(v,Y);
      }
      return {w:u-x,h:v-y,p:[(ancho-x-u)/2,(alto-y-v)/2,a]};
    }
    function encajar(pts){
      let mejor=null,valor=-Infinity,ampliada=null;
      for(const a of angulos){
        const b=caja(pts,a);
        const w=Max(ancho,b.w+2*borde),h=Max(alto,b.h+2*borde);
        const coste=w*h+.1*(w+h)**2;
        if(!ampliada||coste<ampliada.coste)ampliada={ancho:ceil(w-1e-7),alto:ceil(h-1e-7),coste};
        if(b.w>W+1e-7||b.h>H+1e-7)continue;
        const v=b.w/Max(1,W)+b.h/Max(1,H)+b.w*b.h/Max(1,W*H);
        if(v>valor+1e-8){valor=v;mejor=b;}
      }
      return {mejor,ampliada};
    }
    const separados=(a,b)=>a.u+25<=b.x||b.u+25<=a.x||a.v+25<=b.y||b.v+25<=a.y;
    function limpia(cajas,uniones){
      const vecinos=cajas.map(()=>[]);
      for(const [i,,j] of uniones){vecinos[i].push(j);vecinos[j].push(i);}
      let cruce=false;
      for(let i=0;i<cajas.length;i++){
        const cerca=new Set([i]);
        for(let k=0;k<3;k++)for(const j of [...cerca])for(const h of vecinos[j])cerca.add(h);
        const a=cajas[i];
        for(let j=i+1;j<cajas.length;j++){
          const b=cajas[j];
          if(vecinos[i].includes(j)||separados(a,b))continue;
          const junto=cerca.has(j);   // cerca de un desvío, los ramales arrancan a 13 mm
          for(const p of a.seg)for(const q of b.seg){
            if(separados(p,q))continue;
            const d=distancia2(p.a,p.b,q.a,q.b);
            if(d>=(junto?156:625-1e-7))continue;
            if(Max(p.lo-q.hi,q.lo-p.hi)<paso-1e-6)return false;
            if(d<324&&!junto)cruce=true;
          }
        }
        if((i&15)===15&&!tiempo())return false;
      }
      return cruce;
    }
    const intentos=new Set();
    function evaluar(l,tipo,identidad){
      if(!l.length||!tiempo()||intentos.has(identidad))return false;
      intentos.add(identidad);
      if(!quitar(stock,l))return false;
      let altura=0,pendiente=0;
      for(const q of l){
        if(!q.p.every(Number.isFinite)||!q.z.every(Number.isFinite)||!Number.isFinite(q.pe))return false;
        if(abs(q.pe)>cuesta+1e-7||q.s.t==="d"&&q.pe)return false;
        pendiente=Max(pendiente,abs(q.pe));
        for(const z of q.z){
          if(z< -1e-7)return false;
          altura=Max(altura,z);
        }
      }
      if(altura<paso-1e-7)return false;
      const clave=tipo+"|"+l.map(q=>q.s.r).sort().join("|");
      const L=suma(l,q=>suma(q.f.rutas,r=>r.largo));
      const d=l.filter(q=>q.s.t==="d").length;
      const g=geometria(l),{mejor:b,ampliada}=encajar(g.pts);
      if(!b&&(resultados.size||espacio&&espacio.coste<=ampliada.coste))return false;
      const u=T.uniones(l,{mm:1,grados:1,dz:1});
      if(T.grupo(l.length,u.uniones,0).size!==l.length)return false;
      if(u.uniones.length-l.length+1!==(tipo==="pisos"?2:1))return false;
      if(tipo==="puente"&&u.libres.length)return false;
      const valor=L+200*d-160*u.libres.length-260*pendiente/cuesta+
        (b?420*(b.w/Max(W,1)+b.h/Max(H,1))+300*b.w*b.h/Max(1,W*H):0);
      if(b&&resultados.has(clave)&&resultados.get(clave).valor>=valor-1e-7)return true;
      if(!limpia(g.cajas,u.uniones))return false;
      if(!b){espacio=ampliada;return false;}
      const montada=l.map(q=>({...q,p:comp(b.p,q.p)}));
      const union=T.uniones(montada,{mm:1,grados:1,dz:1});
      if(union.libres.length!==u.libres.length||
        T.grupo(l.length,union.uniones,0).size!==l.length)return false;
      const piezas=montada.map(({s,p:[x,y,a],e,z,pe})=>({r:s.r,x,y,a,e,z:z[0],pe}));
      resultados.set(clave,{valor,p:{tipo,piezas,largo:L,desvios:d,libres:u.libres.length,altura}});
      return true;
    }

    // Dos retornos desplazados se cruzan en el extremo derecho.
    function plegada(R,ar,v,w,L,extra=[]){
      const id=["v",R,v.L,w.L,L.L,longitud(extra)].join("/");
      if(intentos.has(id))return;
      const l=[],h=paso+.02;
      let p=origen;
      const poner=a=>{p=tramo(l,p,a);};
      poner(ar[0]);poner(v.a);poner(extra);poner(ar[1]);
      const i=l.length;
      poner(L.a);poner(ar[2]);poner(extra);poner(ar[3]);poner(L.a);
      const j=l.length;
      poner(ar[4]);poner(v.a);poner(extra);poner(ar[5]);
      const k=l.length;
      poner(L.a);poner(w.a);poner(ar[6]);poner(v.a);poner(v.a);
      poner(extra);poner(ar[7]);poner(w.a);poner(L.a);
      if(hypot(p[0],p[1])>.99||abs(T.gira(p[2]))>.99)return;
      if(!perfil(l,0,i,0,0)||!perfil(l,i,j,0,h)||
        !perfil(l,j,k,h,h)||!perfil(l,k,l.length,h,0))return;
      evaluar(l,"puente",id);
    }
    function vueltas(rapida){
      for(const R of cuartosCurva){
        if(!tiempo())return;
        const ar=sectores(R,90,8);
        if(!ar)continue;
        const minimo=Max(0,(subida+.7-PI*R)/2);
        const disponibleV=(menor-2*R)/2;
        const vv=muestra(cuartos,[Max(32,min(111,disponibleV)),55,90,33,150,disponibleV,222],
          rapida?1:3,27,Max(250,disponibleV+1));
        for(const v of vv){
          if(!tiempo())return;
          const ww=muestra(pares,[v.L,55,111,33,180,Max(30,mayor-2*R-minimo)],
            rapida?1:2,27,Max(300,mayor-2*R));
          for(const w of ww){
            if(!tiempo())return;
            const tope=mayor-2*R-w.L;
            const ll=muestra(cuartos,[tope,tope*.9,minimo+1,(tope+minimo)/2,
              minimo+120,tope*.75,600,800,1000],rapida?1:3,minimo,Max(tope+1,minimo+350));
            for(const L of ll){
              if(!tiempo())return;
              if(!quitar(stock,v.a,v.a,v.a,v.a,w.a,w.a,L.a,L.a,L.a,L.a))continue;
              plegada(R,ar,v,w,L);
              if(rapida&&resultados.size>=5)return;
            }
            if(rapida&&ww.indexOf(w)>=2)break;
          }
          if(rapida&&vv.indexOf(v)>=2)break;
        }
      }
    }

    // Ocho de tangentes perpendiculares, sin pieza de cruce.
    function ocho(R,S,a,b,recta1,recta2,alargar=[]){
      const D=R+S,L1=longitud(recta1),L2=longitud(recta2);
      const id=["o",R,S,L1,L2,longitud(alargar)].join("/");
      if(intentos.has(id))return;
      const l=[];
      let p=origen;
      function lazo(serie,e){
        let ang=0,uno=false,dos=false;
        for(const s of serie){
          p=tramo(l,p,[e?{s,e:true}:s]);
          ang+=s.A;
          if(alargar.length&&!uno&&abs(ang-45)<.001){
            p=tramo(l,p,alargar);uno=true;
          }
          if(alargar.length&&!dos&&abs(ang-225)<.001){
            p=tramo(l,p,alargar);dos=true;
          }
        }
        return !alargar.length||uno&&dos;
      }
      if(!lazo(a,false))return;
      const i=l.length;
      p=tramo(l,p,recta1);
      const j=l.length;
      if(!lazo(b,true))return;
      const k=l.length;
      p=tramo(l,p,recta2);
      if(abs(T.gira(p[2]))>.99)return;
      const error=hypot(p[0],p[1]);
      if(error>.94*l.length)return;
      // Distribuir el pequeño error de cierre entre las juntas.
      if(error>1e-8)for(let t=0;t<l.length;t++){
        l[t].p[0]-=p[0]*t/l.length;
        l[t].p[1]-=p[1]*t/l.length;
      }
      const h=paso+.02;
      function meseta(desde,hasta,centro){
        let x=0,u=hasta,v=desde;
        for(let t=desde;t<hasta;t++){
          const y=x+l[t].f.rutas[0].largo;
          if(y>=centro-32&&x<=centro+32){u=min(u,t);v=Max(v,t+1);}
          x=y;
        }
        return [u,v];
      }
      const [u,v]=meseta(i,j,L1*R/D),[m,n]=meseta(k,l.length,L2*S/D);
      if(u>=v||m>=n)return;
      const orden=l.slice(n).concat(l.slice(0,n));
      const A=l.length-n+u,B=l.length-n+v,C=l.length-n+m;
      if(!perfil(orden,0,A,0,h)||!perfil(orden,A,B,h,h)||
        !perfil(orden,B,C,h,0)||!perfil(orden,C,orden.length,0,0))return;
      evaluar(orden,"puente",id);
    }
    function ochos(rapida){
      for(const R of radios)for(const S of radios){
        if(!tiempo())return;
        const a=arcos(R,270);
        if(!a)continue;
        const b=arcos(S,270,quitar(stock,a));
        if(!b)continue;
        const D=R+S;
        const opciones=cercanas(pares,D,rapida?3:8,D-22,D+22);
        for(const q of opciones){
          if(!tiempo())return;
          const extensiones=muestra(cuartos,[0,(mayor-2.42*D)/2,
            (subida-4.71*min(R,S)-D+100)/2,111,222,333,444,555],
            rapida?1:2,0,Max(500,mayor/2));
          for(const e of extensiones){
            if(!tiempo())return;
            if(!quitar(stock,q.a,q.a,e.a,e.a,e.a,e.a))continue;
            ocho(R,S,a,b,q.a,q.a,e.a);
            if(rapida&&resultados.size>=7)return;
          }
        }
        if(!rapida){
          for(const q of cercanas(lineas,D,6,D-15,D+15)){
            const c=quitar(stock,q.a);
            if(!c)continue;
            const z=recta(c,D,12);
            if(z)ocho(R,S,a,b,q.a,z);
          }
        }
      }
    }

    // Un óvalo con el desvío situado en su lado recto.
    function anillo(d,ram,inicioRampa,signo,R,ar,vertical,frente,cola,opuesto,z,ajuste){
      const A=d.ramas[ram][2];
      const ang=-A+signo*ajuste;
      const p=comp([inicioRampa[0],inicioRampa[1],ang],
        T.inversa([d.ramas[ram][0],d.ramas[ram][1],0]));
      const l=[pieza(d,p,false,z)];
      let q=comp(p,forma(d).puertos[1]);
      const poner=a=>{q=tramo(l,q,a,z);};
      const curva=a=>poner(signo>0?a:espejo(a));
      poner(frente);
      curva(ar[0]);poner(vertical);curva(ar[1]);
      poner(opuesto);
      curva(ar[2]);poner(vertical);curva(ar[3]);
      poner(cola);
      if(hypot(q[0]-p[0],q[1]-p[1])>.99||abs(T.gira(q[2]-p[2]))>.99)return null;
      return l;
    }

    // La rampa describe una U entre dos desvíos enfrentados.
    function pisos(){
      if(desvios.length===0||!cuartosCurva.length)return;
      const manos=[];
      for(const d of desvios)for(let i=1;i<d.ramas.length;i++){
        const A=d.ramas[i][2];
        if(A>0&&A<80)for(const f of desvios)for(let j=1;j<f.ramas.length;j++){
          const B=f.ramas[j][2];
          if(B<0&&abs(A+B)<.01&&quitar(stock,[d,f]))manos.push({d,f,i,j,A});
        }
      }
      if(!manos.length)return;
      const unicas=new Map();
      for(const m of manos){
        const k=[m.A,largo(m.d),largo(m.f),...m.d.ramas[m.i],...m.f.ramas[m.j]].join("/");
        if(!unicas.has(k))unicas.set(k,m);
      }
      const combinaciones=[];
      for(const R of cuartosCurva){
        const a=sectores(R,90,2);
        if(!a)continue;
        const c=quitar(stock,...a);
        for(const U of cuartosCurva){
          const b=sectores(U,90,4,c);
          if(!b)continue;
          const resto=quitar(c,...b);
          for(const V of cuartosCurva){
            const e=sectores(V,90,4,resto);
            if(!e)continue;
            combinaciones.push({R,U,V,a,b,e});
          }
        }
      }
      combinaciones.sort((a,b)=>a.R-b.R||abs(a.U-a.R)+abs(a.V-a.R)-abs(b.U-b.R)-abs(b.V-b.R));
      const fichas=[...unicas.values()];
      let encontrados=0;
      const cacheRectas=new Map();
      function obtener(c,L){
        if(abs(L)<.005)return [];
        const k=round(L*100)+":"+rectas.map(s=>min(c[s.r],ceil(L/s.L))).join(",");
        if(cacheRectas.has(k))return cacheRectas.get(k);
        const a=recta(c,L,.2);
        if(cacheRectas.size<1600)cacheRectas.set(k,a);
        return a;
      }
      function construir(c,d,rama,R,ar,signo,origenR,L,otro,Rampa,D,ajuste,z,preferencia){
        const A=abs(d.ramas[rama][2])-ajuste;
        const s=sin(A*rad),co=cos(A*rad);
        const [x,y]=d.ramas[rama],B=abs(y);
        const centroX=x+L*co-Rampa*s;
        const centroY=B+L*s+Rampa*co;
        const verticalMin=Max(0,centroY+Rampa+25.15-2*R);
        const vs=muestra(pares,[verticalMin,verticalMin+27,verticalMin+56,verticalMin+110],
          3,verticalMin,verticalMin+230).sort((a,b)=>a.L-b.L);
        const frenteMin=Max(0,centroX+Rampa+25.2-R-largo(d));
        const colaMin=Max(0,L-otro-145);
        const colas=muestra(lineas,[colaMin,colaMin+35,colaMin+80,0],
          2,colaMin,colaMin+200).sort((a,b)=>a.L-b.L);
        const frentes=muestra(lineas,[frenteMin,frenteMin+35,frenteMin+100,frenteMin+170],
          3,frenteMin,frenteMin+280).sort((a,b)=>a.L-b.L);
        if(preferencia&&frentes.length>1){
          const q=frentes.shift();frentes.splice(min(preferencia,frentes.length),0,q);
        }
        for(const v of vs){
          const c1=quitar(c,v.a,v.a);
          if(!c1)continue;
          for(const t of colas){
            const c2=quitar(c1,t.a);
            if(!c2)continue;
            for(const f of frentes){
              if(!tiempo())return null;
              const c3=quitar(c2,f.a);
              if(!c3)continue;
              const op=obtener(c3,largo(d)+f.L+t.L);
              if(!op)continue;
              const resto=quitar(c3,op);
              if(!resto)continue;
              const l=anillo(d,rama,origenR,signo,R,ar,v.a,f.a,t.a,op,z,ajuste);
              if(l)return {l,c:resto,k:[v.L,f.L,t.L].join(",")};
            }
          }
        }
        return null;
      }

      function probar(m,g,aa,bb,v,ajuste,preferencia=0){
        if(!tiempo())return;
        const {d,f,i,j}=m,{R,U,V,a,b,e}=g;
        const L=aa.L,M=bb.L,D=2*R+v.L;
        const base=quitar(stock,[d,f],...a,...b,...e,aa.a,bb.a,v.a);
        if(!base)return;
        const len=L+M+PI*R+v.L;
        if(len<subida+.01)return;
        const h=paso+.01;
        if(h*100/len>cuesta+1e-8)return;
        const rampa=[];
        const p=tramo(rampa,origen,[...aa.a,...a[0],...v.a,...a[1],...bb.a],0,h*100/len);
        const id=["p",d.r,f.r,R,U,V,L,M,v.L,ajuste,preferencia].join("/");
        if(intentos.has(id))return;
        const abajo=construir(base,d,i,U,b,1,origen,L,M,R,D,ajuste,0,preferencia);
        if(!abajo)return;
        const arriba=construir(abajo.c,f,j,V,e,-1,p,M,L,R,D,ajuste,h,preferencia);
        if(!arriba)return;
        if(evaluar([...abajo.l,...rampa,...arriba.l],"pisos",id))encontrados++;
      }

      // Primero se prueban rampas compactas con las dos ramas desiguales.
      for(const m of fichas.slice(0,3)){
        for(const g of combinaciones.slice(0,24)){
          if(!tiempo())return;
          const t=Max(0,subida-PI*g.R);
          const objetivos=[
            [t*.67,t*.335],[t*.335,t*.67],[t*.6,t*.41],[t*.41,t*.6],
            [t*.51,t*.51],[t*.54,t*.54],[t*.7,t*.36],
            [t*.36,t*.7],[t*.65,t*.45],[t*.45,t*.65]
          ];
          for(const [x,y] of objetivos){
            for(const aa of cercanas(lineas,x,2,0,limite)){
              for(const bb of cercanas(lineas,Max(y,t-aa.L+.5),2,0,limite)){
                if(!tiempo())return;
                if(aa.L+bb.L<t+.01)continue;
                for(const ajuste of [.95,0]){
                  probar(m,g,aa,bb,lineas[0],ajuste);
                  if(encontrados>=3)return;
                }
              }
            }
          }
        }
      }
      for(const m of fichas){
        for(const g of combinaciones){
          if(!tiempo())return;
          const verticales=muestra(lineas,[0,55,110,160,220],1,0,260);
          for(const v of verticales){
            const t=Max(0,subida-PI*g.R-v.L);
            const ramas=muestra(lineas,[t/2,t*.33,t*.67,t*.4,t*.6,t*.75,t*.25,
              t*.55,t*.8,mayor*.35,mayor*.45],3,0,Max(t,mayor*.7));
            for(const aa of ramas){
              const otras=muestra(lineas,[t-aa.L+1,t-aa.L+55,aa.L,t*.55],
                2,Max(0,t-aa.L),Max(t+150,mayor*.7));
              for(const bb of otras){
                if(!tiempo())return;
                for(const ajuste of [.95,0,.5]){
                  probar(m,g,aa,bb,v,ajuste,encontrados?1:0);
                  if(encontrados>=6)return;
                }
              }
            }
          }
        }
      }
    }

    // Variante plegada con dos radios y retornos concéntricos.
    function concentricas(){
      for(const R of medios)for(const S of medios){
        if(!tiempo())return;
        if(S-R<27)continue;
        const a=sectores(R,180,2);
        if(!a)continue;
        const b=sectores(S,180,2,quitar(stock,...a));
        if(!b)continue;
        const gap=S-R;
        const minL=Max(0,(subida-PI*R)/2);
        const xs=muestra(cuartos,[mayor-2*S,mayor-2*S-100,minL+5,400,600,800,1000],
          3,minL,Max(minL+250,mayor-2*R));
        const offsets=muestra(pares,[gap,2*gap,111,222,333],2,27,Max(400,mayor/3));
        for(const q of xs)for(const w of offsets){
          if(!tiempo())return;
          const L=q.a,M=w.a,l=[];
          if(!quitar(stock,L,L,L,L,M,M,...a,...b))continue;
          let p=origen;
          p=tramo(l,p,a[0]);
          const i=l.length;
          p=tramo(l,p,[...L,...b[0],...L]);
          const j=l.length;
          p=tramo(l,p,b[1]);
          const k=l.length;
          p=tramo(l,p,[...L,...M,...a[1],...M,...L]);
          if(hypot(p[0],p[1])>.99)continue;
          const h=paso+.02;
          if(!perfil(l,0,i,0,0)||!perfil(l,i,j,0,h)||
            !perfil(l,j,k,h,h)||!perfil(l,k,l.length,h,0))continue;
          evaluar(l,"puente",["c",R,S,q.L,w.L].join("/"));
        }
      }
    }

    // Reservar tiempo para las dos familias de circuitos.
    if(tiempo())vueltas(true);
    if(tiempo())ochos(true);
    if(tiempo()&&desvios.length)pisos();
    if(tiempo())concentricas();
    if(tiempo())vueltas(false);
    if(tiempo())ochos(false);

    // Intercalar rectas verticales en los cuatro retornos.
    if(tiempo()){
      for(const R of cuartosCurva){
        if(!tiempo())break;
        const ar=sectores(R,90,8);
        if(!ar)continue;
        const vv=muestra(cuartos,[35,55,90,110,150],2,27,220);
        for(const v of vv){
          const extras=muestra(cuartos,[menor-2*R-2*v.L,55,111,170,220],
            2,1,Max(1,menor-2*R-2*v.L));
          for(const e of extras){
            const minimo=Max(0,(subida-PI*R-e.L+.7)/2);
            const ww=muestra(pares,[v.L,55,111,180],2,27,300);
            for(const w of ww){
              if(!tiempo())break;
              const tope=mayor-2*R-w.L;
              const ll=muestra(cuartos,[tope,minimo+1,(tope+minimo)/2,tope*.85],
                2,minimo,Max(minimo+100,tope));
              for(const L of ll){
                if(!tiempo())break;
                if(quitar(stock,v.a,v.a,v.a,v.a,e.a,e.a,e.a,e.a,w.a,w.a,
                  L.a,L.a,L.a,L.a))plegada(R,ar,v,w,L,e.a);
              }
            }
          }
        }
      }
    }

    const orden=[...resultados.values()].sort((a,b)=>b.valor-a.valor);
    const primeros=[],otros=[],vistos=new Set();
    for(const {p} of orden){
      (vistos.has(p.tipo)?otros:primeros).push(p);
      vistos.add(p.tipo);
    }
    const propuestas=primeros.concat(otros).slice(0,Max(0,floor(max)));
    let falta=null;
    if(!orden.length)falta=espacio?
      {motivo:"espacio",ancho:espacio.ancho,alto:espacio.alto}:{motivo:"nada"};
    return {propuestas,falta};
  }
  // Primero, derecho en el tablero. Torcido, solo lo que derecho no cabe.
  function proponer(sistema,inventario,tablero,op={}){
    const t=Date.now(),ms=op.ms||1500,r=busca(sistema,inventario,tablero,{...op,ms:ms*.75},[0,90]);
    if(r.falta&&r.falta.motivo!=="espacio")return r;
    const q=busca(sistema,inventario,tablero,{...op,ms:Math.max(ms*.25,ms-(Date.now()-t))},[0,90,45,135,15,75,105,165,30,60,120,150,5,85,95,175]);
    if(r.falta)return q;
    const tipos=new Set(r.propuestas.map(p=>p.tipo)),otras=q.propuestas.filter(p=>!tipos.has(p.tipo)&&tipos.add(p.tipo)),n=new Set(r.propuestas.map(p=>p.tipo)).size;
    r.propuestas.splice(n,0,...otras);
    r.propuestas.length=Math.min(r.propuestas.length,op.max??6);
    return r;
  }
  return {proponer};
})();
if(typeof module!=="undefined")module.exports=Niveles;
