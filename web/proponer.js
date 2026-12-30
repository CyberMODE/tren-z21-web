const Proponer=(()=>{
  "use strict";
  const T=typeof Trazado!=="undefined"?Trazado:require("./trazado.js");
  const {abs,min,max:Max,round,floor,ceil,hypot,sin,cos,PI}=Math;
  const rad=PI/180, origen=[0,0,0];
  const comp=T.componer, inv=T.inversa;
  const opuesto=([x,y,a])=>[x,y,T.gira(a+180)];
  const distancia=(a,b)=>hypot(a[0]-b[0],a[1]-b[1]);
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

  function busca(sistema,inventario,{ancho,alto},{ms=1500,semilla=1,max=6,margen=10}={},angulos){
    const reloj=typeof performance!=="undefined"?()=>performance.now():()=>Date.now();
    const inicio=reloj();
    // Cada clase de circuito tiene su parte del tiempo: con muchas piezas, la primera se lo comería todo.
    let fin=inicio+ms*.2;
    const tiempo=()=>reloj()<fin,plazo=parte=>{fin=inicio+Max(0,ms-5)*parte;};
    let estado=(semilla>>>0)||0x9e3779b9;
    function azar(){
      estado^=estado<<13;estado^=estado>>>17;estado^=estado<<5;
      return (estado>>>0)/4294967296;
    }
    function mezcla(a){
      a=a.slice();
      for(let i=a.length-1;i>0;i--){
        const j=floor(azar()*(i+1));
        [a[i],a[j]]=[a[j],a[i]];
      }
      return a;
    }
    const borde=sistema.ancho/2+margen,W=ancho-2*borde,H=alto-2*borde;
    const limite=hypot(Max(0,W),Max(0,H)),stock=Object.create(null);
    const catalogo=sistema.piezas.filter(s=>!["p","f"].includes(s.t)&&
      !(s.t==="r"&&/ajustable/i.test(s.n||"")));
    for(const s of catalogo)stock[s.r]=Max(0,floor(+inventario[s.r]||0));
    const hay=catalogo.filter(s=>stock[s.r]>0);
    const rectas=hay.filter(s=>s.t==="r").sort((a,b)=>!!a.n-!!b.n||b.L-a.L);
    const curvas=hay.filter(s=>s.t==="c").sort((a,b)=>a.R-b.R||b.A-a.A);
    const desvios=hay.filter(s=>s.t==="d"),topes=hay.filter(s=>s.t==="b");
    const cruces=hay.filter(s=>s.t==="x"&&s.A&&s.rutas.length===2);
    const directos=desvios.filter(s=>s.ramas[0][1]===0&&s.ramas[0][2]===0);
    const largo=s=>s.t==="d"?s.ramas[0][0]:s.L;
    const formas=new Map(),resultados=new Map();
    const vacio={propuestas:[],falta:{motivo:"vacio"}};
    if(!rectas.length&&!curvas.length)return vacio;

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
    function pieza(s,p,e=false){
      return {s,p,e,f:forma(s,e),z:0};
    }
    // El sentido de recorrido es independiente del espejo.
    function tramo(lista,inicio,serie,ajuste=0){
      let p=inicio;
      for(const x of serie){
        const s=x.s||x,e=!!x.e&&s.t==="c",f=forma(s,e);
        const i=x.rev?1:0,j=x.rev?0:1;
        const q=T.colocar(f,i,p);
        lista.push(pieza(s,q,e));
        if(s.t!=="b")p=comp(q,f.puertos[j]);
        if(ajuste)p=comp(p,[ajuste,0,0]);
      }
      return p;
    }
    const puerto=(q,i)=>comp(q.p,q.f.puertos[i]);
    function puntos(lista){
      const a=[];
      for(const q of lista)for(const r of q.f.rutas)
        for(const [x,y] of r.pts)a.push(comp(q.p,[x,y,0]));
      return a;
    }
    function caja(pts,a){
      const c=cos(a*rad),s=sin(a*rad);
      let x=Infinity,y=Infinity,u=-Infinity,v=-Infinity;
      for(const p of pts){
        const X=c*p[0]-s*p[1],Y=s*p[0]+c*p[1];
        x=min(x,X);u=Max(u,X);y=min(y,Y);v=Max(v,Y);
      }
      return {w:u-x,h:v-y,p:[(ancho-x-u)/2,(alto-y-v)/2,a]};
    }
    function encajar(lista){
      const pts=puntos(lista);
      let mejor=null,valor=-Infinity;
      for(const a of angulos){
        const b=caja(pts,a);
        if(b.w>W+1e-7||b.h>H+1e-7)continue;
        const v=b.w/Max(1,W)+b.h/Max(1,H);
        if(v>valor+1e-9){mejor=b;valor=v;}
      }
      return mejor;
    }

    // Muestreo de los ejes y búsqueda local de interferencias.
    function limpia(l,u){
      const vecinos=l.map(()=>new Set());
      for(const [i,,j] of u){vecinos[i].add(j);vecinos[j].add(i);}
      const cerca=vecinos.map((_,i)=>{
        const a=new Set([i]);
        for(let k=0;k<3;k++)for(const j of [...a])for(const h of vecinos[j])a.add(h);
        return a;
      });
      const red=new Map(),paso=25;
      for(let i=0;i<l.length;i++){
        const q=l[i],pts=[],solapes=new Map();
        for(const r of q.f.rutas)for(let k=1;k<r.pts.length;k++){
          const a=r.pts[k-1],b=r.pts[k],n=Max(1,ceil(distancia(a,b)/6));
          for(let j=0;j<=n;j++)pts.push(comp(q.p,[
            a[0]+(b[0]-a[0])*j/n,a[1]+(b[1]-a[1])*j/n,0]));
        }
        for(const [x,y] of pts){
          const X=floor(x/paso),Y=floor(y/paso),tocados=new Set();
          for(let a=X-1;a<=X+1;a++)for(let b=Y-1;b<=Y+1;b++){
            const celda=red.get(a+","+b);
            if(!celda)continue;
            for(const [h,u,v] of celda){
              const d=(x-u)**2+(y-v)**2;
              if(d<625.000001&&!cerca[i].has(h))return false;
              // Junto a un desvío los ramales arrancan a 13 mm; menos, es que se pisan.
              if(d<156&&!vecinos[i].has(h))return false;
              if(d<16)tocados.add(h);
            }
          }
          for(const h of tocados)solapes.set(h,(solapes.get(h)||0)+1);
        }
        for(const n of solapes.values())if(n>pts.length*.4)return false;
        for(const [x,y] of pts){
          const k=floor(x/paso)+","+floor(y/paso);
          if(!red.has(k))red.set(k,[]);
          red.get(k).push([i,x,y]);
        }
      }
      return true;
    }
    function evaluar(lista,tipo,guardar=true){
      if(!lista.length||!tiempo()||!quitar(stock,lista))return false;
      const b=encajar(lista);
      if(!b)return false;
      const l=lista.map(q=>({...q,p:comp(b.p,q.p)}));
      const u=T.uniones(l,{mm:1,grados:1});
      if(T.grupo(l.length,u.uniones,0).size!==l.length)return false;
      const ciclos=u.uniones.length-l.length+1;
      if(tipo==="linea"?ciclos!==0:ciclos<1)return false;
      if(["apartadero","doble","ocho"].includes(tipo)&&ciclos<2)return false;
      if((tipo==="ovalo"||tipo==="sinuoso")&&u.libres.length)return false;
      const d=l.filter(q=>q.s.t==="d").length;
      const L=suma(l,q=>suma(q.f.rutas,r=>r.largo));
      const clave=tipo+"|"+l.map(q=>q.s.r).sort().join("|");
      // Un desvío que no lleva a ningún sitio no suma: estorba.
      const cojos=u.libres.filter(([i])=>l[i].s.t==="d").length;
      const valor=L+45*l.length+290*d-600*cojos-135*u.libres.length+
        260*(b.w/Max(W,1)+b.h/Max(H,1))+180*b.w*b.h/Max(1,W*H);
      if(guardar&&resultados.has(clave)&&resultados.get(clave).valor>=valor-1e-7)return true;
      if(!limpia(l,u.uniones))return false;
      if(guardar){
        const piezas=l.map(({s,p:[x,y,a],e})=>({r:s.r,x,y,a,e}));
        resultados.set(clave,{valor,p:{tipo,piezas,largo:L,desvios:d,libres:u.libres.length}});
      }
      return true;
    }

    // Sumas acotadas en centésimas, con reconstrucción de piezas.
    function sumas(tipos,c,tope,medida=largo,escala=100,cap=6000){
      const tabla=new Sumas(),T1=tabla.m,M=round(tope*escala);
      for(const s of tipos){
        const v=round(medida(s)*escala);
        if(v<=0||!c[s.r])continue;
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
    function buscar(tabla,mm,tol=1){
      const k=round(mm*100);
      for(let i=0;i<=round(tol*100);i++){
        const a=tabla.get(k+i)||tabla.get(k-i);
        if(a)return a;
      }
      return null;
    }
    // Con una tabla ya hecha: si ahí no sale ese largo, tampoco con menos piezas; y si su reparto vale, no hay que rehacerla.
    function repartir(tabla,c,L){
      const a=buscar(tabla,L);
      return !a||quitar(c,a)?a:buscar(sumas(rectas,c,L+1),L);
    }
    function iguales(c,tope,tipos=rectas){
      const mitad={};
      for(const s of tipos)mitad[s.r]=floor(c[s.r]/2);
      const pares=[...sumas(tipos,mitad,tope)].map(([k,a])=>[k/100,a,a]);
      const todos=sumas(tipos,c,tope),vistos=new Set(pares.map(a=>round(a[0]*100)));
      let intentos=0;
      for(const [k,a] of [...todos].sort((a,b)=>b[0]-a[0])){
        if(vistos.has(k)||!tiempo()||intentos++>45)continue;
        const resto=quitar(c,a),b=buscar(sumas(tipos,resto,k/100+1),k/100);
        if(b)pares.push([k/100,a,b]);
      }
      return pares.sort((a,b)=>b[0]-a[0]);
    }

    // Dos arcos de igual geometría pueden usar referencias distintas.
    const medios=[],claves=new Set();
    function medio(a,b){
      if(!a||!b||!quitar(stock,a,b))return;
      const k=a.map(s=>s.r).join(",")+"|"+b.map(s=>s.r).join(",");
      if(claves.has(k))return;
      claves.add(k);medios.push({a,b,R:a.every(s=>s.R===a[0].R)?a[0].R:0});
    }
    const radios=[...new Set(curvas.map(s=>s.R))];
    for(const R of radios){
      const grupo=curvas.filter(s=>s.R===R);
      for(const orden of [grupo,grupo.slice().reverse()]){
        const a=sumas(orden,stock,180,s=>s.A).get(18000);
        if(a)medio(a,sumas(orden,quitar(stock,a),180,s=>s.A).get(18000));
        for(const s of grupo){
          const n=180/s.A;
          if(Number.isInteger(n)&&stock[s.r]>=2*n)medio(repetir(s,n),repetir(s,n));
        }
      }
    }
    const mitad=Object.fromEntries(curvas.map(s=>[s.r,floor(stock[s.r]/2)]));
    for(let i=0;i<min(28,curvas.length*5)&&tiempo();i++){
      const a=sumas(i?mezcla(curvas):curvas,mitad,180,s=>s.A).get(18000);
      if(a){const b=i?mezcla(a):a;medio(b,b);}
    }
    function anillo(m,a=[],b=[],inicio=origen){
      const l=[];
      tramo(l,inicio,[...a,...m.a,...b,...m.b]);
      return l;
    }
    let espacio=null;
    const bases=[];
    for(const m of medios){
      const l=anillo(m),b=caja(puntos(l),0);
      const w=m.R?2*m.R:b.w,h=m.R?2*m.R:b.h;
      if(!espacio||w*h<espacio.area)espacio={area:w*h,ancho:w+2*borde,alto:h+2*borde};
      if(evaluar(l,"ovalo"))bases.push(m);
    }
    const pares=iguales(stock,limite);
    for(const m of bases){
      let n=0;
      for(const [L,a,b] of pares){
        if(!tiempo()||n>=6)break;
        if(m.R&&L>limite-2*m.R+1)continue;
        if(evaluar(anillo(m,a,b),"ovalo"))n++;
      }
    }

    // Completar ramales, probando primero los más largos y las toperas.
    function ramificar(l,tipo){
      if(!evaluar(l,tipo))return;
      const inicial=l.slice();
      for(const q of inicial){
        if(q.s.t!=="d"||!tiempo())continue;
        for(let j=2;j<q.f.puertos.length;j++){
          const c=quitar(stock,l),p=puerto(q,j),A=q.f.puertos[j][2];
          const opciones=curvas.filter(s=>c[s.r]&&abs(s.A-abs(A))<.01)
            .map(s=>[{s,e:A>0}]);
          opciones.push([]);
          const lineas=[...sumas(rectas,c,limite)].sort((a,b)=>b[0]-a[0]);
          let mejor=null,peso=-1;
          for(const curva of opciones){
            let pruebas=0;
            for(const [k,a] of lineas){
              if(!tiempo()||pruebas++>38||k/100+250<peso)break;
              for(const t of [...topes.filter(s=>c[s.r]),null]){
                const extra=[...curva,...a,...(t?[t]:[])];
                if(!extra.length)continue;
                const z=l.slice();tramo(z,p,extra);
                const v=k/100+(t?140+t.L:0)+curva.length*75;
                if(v>peso&&evaluar(z,tipo,false)){mejor=z;peso=v;}
              }
            }
          }
          if(mejor){l=mejor;evaluar(l,tipo);}
        }
      }
    }

    // Apartadero entre dos desvíos enfrentados.
    function apartaderos(m){
      const usados=quitar(stock,m.a,m.b);
      for(const d of directos)for(const f of directos){
        if(!tiempo())return;
        const c=quitar(usados,[d,f]);
        if(!c)continue;
        const A=d.ramas[1][2],B=f.ramas[1][2];
        if(abs(A+B)>.01)continue;
        for(const s of curvas.filter(s=>abs(s.A-abs(A))<.01&&c[s.r]>=2)){
          const resto=quitar(c,[s,s]),arco={s,e:A>0},otro={s,e:B>0};
          const u=comp(d.ramas[1],forma(s,arco.e).puertos[1]);
          const v=comp(f.ramas[1],forma(s,otro.e).puertos[1]);
          if(abs(u[1]+v[1])>1||abs(u[1])<25)continue;
          const tabla=sumas(rectas,resto,limite);
          let hechos=0;
          for(const [k,a] of [...tabla].sort((a,b)=>b[0]-a[0])){
            if(!tiempo()||hechos>=3)break;
            const L=largo(d)+k/100+largo(f),objetivo=L-u[0]-v[0];
            if(objetivo< -1||L+2*m.R>limite+1)continue;
            if(!buscar(tabla,objetivo))continue;
            const c1=quitar(resto,a),b=repartir(tabla,c1,L);
            if(!b)continue;
            const c2=quitar(c1,b),z=repartir(tabla,c2,objetivo);
            if(!z)continue;
            const l=anillo(m,[d,...a,{s:f,rev:true}],b);
            const q=l[a.length+1];
            let p=tramo(l,puerto(l[0],2),[arco]);
            const finRama=tramo(l,puerto(q,2),[otro]);
            const error=finRama[0]-p[0]-suma(z,largo);
            p=comp(p,[error/(z.length+1),0,0]);
            tramo(l,p,z,error/(z.length+1));
            if(evaluar(l,"apartadero"))hechos++;
          }
        }
      }
    }
    plazo(.4);
    for(const m of bases.slice(0,5))if(tiempo())apartaderos(m);

    // Dos anillos concéntricos con una diagonal compartida.
    plazo(.58);
    for(const a of bases)for(const b of bases){
      if(!tiempo()||!a.R||b.R<=a.R)continue;
      const gap=b.R-a.R;
      for(const d of directos)for(const f of directos){
        const [x,y,A]=d.ramas[1],[u,v,B]=f.ramas[1];
        if(!tiempo()||abs(A-B)>.01||abs(abs(y+v)-gap)>1)continue;
        const c=quitar(stock,a.a,a.b,b.a,b.b,[d,f]);
        if(!c)continue;
        const L=x+u,ex=L-largo(d),ey=L-largo(f);
        const p=buscar(sumas(rectas,c,ex+1),ex);
        if(!p)continue;
        const q=buscar(sumas(rectas,quitar(c,p),ey+1),ey);
        if(!q)continue;
        const r=iguales(quitar(c,p,q),L+1).find(z=>abs(z[0]-L)<=1);
        if(!r)continue;
        const exterior=y>0?b:a,interior=y>0?a:b;
        const y0=y>0?-gap:0,y1=y>0?0:-gap;
        const resto=quitar(c,p,q,r[1],r[2]);
        const cuarto=Object.fromEntries(rectas.map(s=>[s.r,floor(resto[s.r]/4)]));
        const extras=[...sumas(rectas,cuarto,limite)].sort((a,b)=>b[0]-a[0]);
        for(const [,z] of extras){
          if(!tiempo())break;
          const l=anillo(exterior,[d,...p,...z],[...r[1],...z],[0,y0,0]);
          l.push(...anillo(interior,[...q,{s:f,rev:true},...z],[...r[2],...z],[0,y1,0]));
          if(evaluar(l,"doble"))break;
        }
      }
    }

    plazo(.68);
    // El cruce determina las dos tangentes y la longitud de cada acceso.
    for(const x of cruces)for(const R of radios){
      if(!tiempo())break;
      const f=forma(x),grupo=curvas.filter(s=>s.R===R);
      for(const i of [2,3]){
        const p=f.puertos[1],q=f.puertos[i],meta=opuesto(q);
        const giro=T.gira(meta[2]-p[2]);
        const A=360-abs(giro),e=giro>0;
        const a=sumas(grupo,stock,A,s=>s.A).get(round(A*100));
        if(!a)continue;
        const c=quitar(stock,a),b=sumas(grupo,c,A,s=>s.A).get(round(A*100));
        if(!b)continue;
        const arcos=a.map(s=>({s,e})),finArco=tramo([],p,arcos);
        const dx=meta[0]-finArco[0],dy=meta[1]-finArco[1];
        const ang=meta[2]*rad;
        if(abs(sin(ang))<1e-8)continue;
        const L2=dy/sin(ang),L1=dx-L2*cos(ang);
        if(min(L1,L2)<-1)continue;
        const l=[pieza(x,origen)];
        let resto=quitar(c,b),ok=true;
        for(const [j,serie] of [[1,a],[0,b]]){
          const inicio=f.puertos[j],partes=[];
          for(const L of [L1,L2]){
            const z=buscar(sumas(rectas,resto,L+2),L,1.5);
            if(!z){ok=false;break;}
            partes.push(z);resto=quitar(resto,z);
          }
          if(!ok)break;
          let t=inicio;
          for(let h=0;h<2;h++){
            const z=partes[h],err=((h?L2:L1)-suma(z,largo))/(z.length+1);
            t=comp(t,[err,0,0]);
            t=tramo(l,t,z,err);
            if(!h)t=tramo(l,t,serie.map(s=>({s,e})));
          }
        }
        if(ok)evaluar(l,"ocho");
      }
    }

    plazo(.88);
    // Sustituir rectas por desvíos, incluso en ambos lados del óvalo.
    for(const m of bases.slice(0,6)){
      if(!tiempo()||!directos.length)break;
      const c=quitar(stock,m.a,m.b);
      const ds=directos.flatMap(s=>repetir(s,min(6,c[s.r])));
      const ordenes=[ds,mezcla(ds),ds.slice().reverse()];
      let hechos=0;
      for(const orden of ordenes)for(let n=min(8,orden.length);n>=1;n--){
        if(!tiempo()||hechos>=7)break;
        const a=orden.slice(0,ceil(n/2)),b=orden.slice(ceil(n/2),n);
        const diferencia=suma(a,largo)-suma(b,largo);
        const relleno=buscar(sumas(rectas,c,abs(diferencia)+1),abs(diferencia));
        if(!relleno)continue;
        (diferencia>=0?b:a).push(...relleno);
        const resto=quitar(c,a,b),extra=iguales(resto,limite);
        for(const [,u,v] of extra){
          if(!tiempo())break;
          const orientar=(s,i)=>s.t==="d"?{s,rev:!!((i+n)%2)}:s;
          const l=anillo(m,[...a.map(orientar),...u],[...b.map(orientar),...v]);
          if(!evaluar(l,"muerta"))continue;
          ramificar(l,"muerta");hechos++;break;
        }
      }
    }

    // Contracurvas simétricas y rectas intercaladas.
    plazo(1);
    for(let i=0;i<100&&bases.length&&tiempo();i++){
      const m=bases[i%bases.length],c=quitar(stock,m.a,m.b);
      const disponibles=curvas.filter(s=>c[s.r]>=4);
      const a=m.a.slice(),b=m.b.slice();
      if(disponibles.length){
        const s=disponibles[floor(azar()*disponibles.length)];
        const j=floor(azar()*(a.length+1));
        a.splice(j,0,{s,e:true},s);b.splice(j,0,{s,e:true},s);
      }else if(m.a.length===m.b.length){
        const s=curvas.find(s=>c[s.r]>=2);
        if(!s)continue;
        const j=a.findIndex((q,k)=>q.A===s.A&&b[k].A===s.A);
        if(j<0)continue;
        const z=curvas.find(q=>q.A===2*s.A&&c[q.r]>=2);
        if(!z)continue;
        a.splice(j,1,{s,e:true},z);b.splice(j,1,{s,e:true},z);
      }else continue;
      const par=pares[floor(azar()*min(12,pares.length))];
      if(!par)continue;
      const j=floor(azar()*(min(a.length,b.length)+1));
      a.splice(j,0,...par[1]);b.splice(j,0,...par[2]);
      const l=[];tramo(l,origen,[...a,...b]);evaluar(l,"sinuoso");
    }

    let falta=null;
    if(!resultados.size){
      const total=sumas(curvas,stock,360,s=>s.A);
      if(total.has(36000)&&espacio){
        falta={motivo:"espacio",ancho:ceil(espacio.ancho-1e-7),alto:ceil(espacio.alto-1e-7)};
      }else{
        let compra=null;
        for(const s of catalogo.filter(s=>s.t==="c")){
          // Dos medias vueltas del mismo radio cierran siempre: cuántas hay que añadir de esta para tenerlas.
          const grupo=catalogo.filter(q=>q.t==="c"&&q.R===s.R);
          for(let n=1;n*s.A<=360+.001&&(!compra||n<=compra.n);n++){
            const c={...stock,[s.r]:stock[s.r]+n},a=sumas(grupo,c,180,q=>q.A).get(18000);
            if(!a||!sumas(grupo,quitar(c,a),180,q=>q.A).has(18000))continue;
            if(!compra||n<compra.n||stock[s.r]&&!stock[compra.r])compra={motivo:"curvas",r:s.r,n};
            break;
          }
        }
        falta=compra||{motivo:"vacio"};
        const tipos=[...desvios,...rectas,...curvas];
        for(let i=0;i<24&&tiempo();i++){
          const c={...stock},l=[];
          let p=origen;
          const orden=i?mezcla(tipos):tipos;
          for(let k=0;k<100&&tiempo();k++){
            let puesto=false;
            for(const s of orden){
              if(!c[s.r])continue;
              for(const e of s.t==="c"?[azar()<.5,azar()>=.5]:[false]){
                const z=l.slice(),q=tramo(z,p,[{s,e,rev:s.t==="d"&&azar()<.5}]);
                if(!encajar(z))continue;
                l.push(z[z.length-1]);p=q;c[s.r]--;puesto=true;break;
              }
              if(puesto)break;
            }
            if(!puesto)break;
          }
          while(l.length&&tiempo()&&!evaluar(l,"linea"))l.pop();
          if(l.length)ramificar(l,"linea");
        }
      }
    }
    const orden=[...resultados.values()].sort((a,b)=>b.valor-a.valor);
    const primeros=[],otros=[],vistos=new Set();
    for(const {p} of orden){
      (vistos.has(p.tipo)?otros:primeros).push(p);vistos.add(p.tipo);
    }
    return {propuestas:primeros.concat(otros).slice(0,Max(0,max)),falta};
  }
  // Primero, derecho en el tablero. Torcido, solo lo que derecho no cabe.
  function proponer(sistema,inventario,tablero,op={}){
    const t=Date.now(),ms=op.ms||1500,r=busca(sistema,inventario,tablero,{...op,ms:ms*.75},[0,90]);
    if(r.falta&&r.falta.motivo!=="espacio")return r;
    const q=busca(sistema,inventario,tablero,{...op,ms:Math.max(ms*.25,ms-(Date.now()-t))},[0,90,15,75,30,60,45,105,120,135,150,165]);
    if(r.falta)return q;
    const tipos=new Set(r.propuestas.map(p=>p.tipo)),otras=q.propuestas.filter(p=>!tipos.has(p.tipo)&&tipos.add(p.tipo)),n=new Set(r.propuestas.map(p=>p.tipo)).size;
    r.propuestas.splice(n,0,...otras);
    r.propuestas.length=Math.min(r.propuestas.length,op.max??6);
    return r;
  }
  return {proponer};
})();
if(typeof module!=="undefined")module.exports=Proponer;
