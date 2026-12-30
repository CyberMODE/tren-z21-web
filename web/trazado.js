// Geometría de las vías: piezas, encaje y cierre de huecos. Milímetros y grados.
const Trazado=(()=>{
  "use strict";
  const rad=Math.PI/180;
  const {sin,cos,tan,abs,hypot,floor,ceil,min,max}=Math;

  function gira(a){
    a%=360;
    return (a<=-180?a+360:a>180?a-360:a)||0;
  }

  function componer([x,y,a],[u,v,b]){
    const c=cos(a*rad),s=sin(a*rad);
    return [x+c*u-s*v,y+s*u+c*v,gira(a+b)];
  }

  function inversa([x,y,a]){
    const c=cos(a*rad),s=sin(a*rad);
    return [-c*x-s*y,s*x-c*y,gira(-a)];
  }

  const punto=p=>[p[0],p[1]];
  const distancia=(p,q)=>hypot(q[0]-p[0],q[1]-p[1]);
  const avanzar=(p,d,a)=>[p[0]+d*cos(a*rad),p[1]+d*sin(a*rad)];
  const recta=(p,q)=>({pts:[punto(p),punto(q)],largo:distancia(p,q),radio:Infinity});

  function arco(p,R,A){
    const n=max(1,ceil(abs(A)/3)),pts=[],signo=A<0?-1:1;
    for(let i=0;i<=n;i++){
      const a=abs(A)*rad*i/n;
      pts.push(punto(componer(p,[R*sin(a),signo*R*(1-cos(a)),0])));
    }
    return {pts,largo:R*abs(A)*rad,radio:R};
  }

  function bezier(p,q){
    const a=gira(p[2]+180),b=q[2],d=distancia(p,q);
    const h=d/(3*cos(gira(b-a)*rad/4)**2);
    const u=avanzar(p,h,a),v=avanzar(q,-h,b);
    const pts=[];
    let largo=0,curvatura=0,anterior=p;
    // Muestreo fino para longitud y curvatura.
    for(let i=0;i<=512;i++){
      const t=i/512,s=1-t;
      const z=[],vel=[],ac=[];
      for(let j=0;j<2;j++){
        const A=p[j],B=u[j],C=v[j],D=q[j];
        z[j]=s**3*A+3*s*s*t*B+3*s*t*t*C+t**3*D;
        vel[j]=3*(s*s*(B-A)+2*s*t*(C-B)+t*t*(D-C));
        ac[j]=6*(s*(C-2*B+A)+t*(D-2*C+B));
      }
      largo+=distancia(anterior,z);
      anterior=z;
      if(i%16===0)pts.push(z);
      const rapidez=hypot(...vel);
      if(rapidez>1e-12)
        curvatura=max(curvatura,abs(vel[0]*ac[1]-vel[1]*ac[0])/rapidez**3);
    }
    return {pts,largo,radio:curvatura<1e-7?Infinity:1/curvatura};
  }

  function enlace(p,q){
    const a=gira(p[2]+180),A=gira(q[2]-a);
    const [x,y]=componer(inversa([p[0],p[1],a]),q);
    if(abs(A)<1e-9&&abs(y)<1e-7&&x>=0)return recta(p,q);
    const s=sin(A*rad);
    if(abs(s)<1e-10)return bezier(p,q);
    const d2=y/s,d1=x-d2*cos(A*rad),t=min(d1,d2);
    if(t<=0)return bezier(p,q);
    const R=t/tan(abs(A)*rad/2);
    const inicio=avanzar(p,d1-t,a);
    const ruta=arco([...inicio,a],R,A);
    if(d1-t>1e-8)ruta.pts.unshift(punto(p));
    if(d2-t>1e-8)ruta.pts.push(punto(q));
    ruta.pts[0]=punto(p);
    ruta.pts[ruta.pts.length-1]=punto(q);
    ruta.largo+=d1+d2-2*t;
    return ruta;
  }

  function forma(spec,op={}){
    const {t,L,R,A,N:n}=spec;
    const puertos=[[0,0,180]],rutas=[];
    const agregar=(a,b,r)=>rutas.push({a,b,...r});
    if(t==="r"||t==="b"){
      const fin=[L,0,0];
      if(t==="r")puertos.push(fin);
      agregar(0,t==="r"?1:-1,recta(puertos[0],fin));
    }else if(t==="c"){
      const r=arco([0,0,0],R,A);
      puertos.push([...r.pts[r.pts.length-1],gira(A)]);
      agregar(0,1,r);
    }else if(t==="d"||t==="x"){
      const ramas=t==="d"?spec.ramas:spec.puertos.slice(1);
      for(const p of ramas)puertos.push([...p]);
      const pares=t==="d"?ramas.map((_,i)=>[0,i+1]):spec.rutas;
      for(const [a,b] of pares)agregar(a,b,enlace(puertos[a],puertos[b]));
    }else if(t==="p"){
      for(let i=1;i<n;i++){
        const a=gira(180+i*360/n);
        puertos.push([R+R*cos(a*rad),R*sin(a*rad),a]);
      }
      for(let i=0;i<n/2;i++)agregar(i,i+n/2,recta(puertos[i],puertos[i+n/2]));
    }else if(t==="f"){
      puertos.push([...(op.fin||[200,0,0])]);
      agregar(0,1,bezier(puertos[0],puertos[1]));
    }
    if(op.espejo){
      for(const p of puertos){p[1]=-p[1]||0;p[2]=gira(-p[2]);}
      for(const r of rutas)for(const p of r.pts)p[1]=-p[1]||0;
    }
    return {puertos,rutas};
  }

  function colocar(f,i,[x,y,a]){
    return componer([x,y,gira(a+180)],inversa(f.puertos[i]));
  }

  function uniones(lista,{mm=1.5,grados=2,dz=0}={}){
    const rejilla=new Map(),todos=[],candidatas=[],uniones=[],libres=[];
    const paso=mm||1;
    lista.forEach(({p,f,z},i)=>f.puertos.forEach((puerto,pi)=>{
      const q=componer(p,puerto),x=floor(q[0]/paso),y=floor(q[1]/paso);
      const actual={i,pi,q,z:Array.isArray(z)?z[pi]:z,usado:false};   // la altura, una o la de cada puerto
      for(let u=x-1;u<=x+1;u++)for(let v=y-1;v<=y+1;v++){
        const celda=rejilla.get(u+","+v);
        if(!celda)continue;
        for(const otro of celda){
          if(otro.i===i||abs(otro.z-actual.z)>dz)continue;
          if(abs(gira(q[2]-otro.q[2]-180))>grados)continue;
          const d=distancia(q,otro.q);
          if(d<=mm)candidatas.push([otro,actual,d]);
        }
      }
      const k=x+","+y;
      if(!rejilla.has(k))rejilla.set(k,[]);
      rejilla.get(k).push(actual);
      todos.push(actual);
    }));
    const orden=(a,b)=>a.i-b.i||a.pi-b.pi;
    candidatas.sort((a,b)=>a[2]-b[2]||orden(a[0],b[0])||orden(a[1],b[1]));
    for(const [a,b,d] of candidatas){
      if(a.usado||b.usado)continue;
      a.usado=b.usado=true;
      uniones.push([a.i,a.pi,b.i,b.pi,d]);
    }
    uniones.sort((a,b)=>a[0]-b[0]||a[1]-b[1]);
    for(const p of todos)if(!p.usado)libres.push([p.i,p.pi]);
    return {uniones,libres};
  }

  function grupo(n,uniones,i){
    const vecinos=Array.from({length:n},()=>[]),vistos=new Set([i]);
    for(const [a,,b] of uniones){vecinos[a].push(b);vecinos[b].push(a);}
    for(const a of vistos)for(const b of vecinos[a])vistos.add(b);
    return vistos;
  }

  function cerrar(juego,desde,hasta,max=6,{mm=1,grados=1}={}){
    const meta=componer(inversa(desde),[hasta[0],hasta[1],gira(hasta[2]+180)]);
    const movimientos=[];
    for(const spec of juego){
      if(spec.t!=="r"&&spec.t!=="c")continue;
      for(const espejo of spec.t==="c"?[false,true]:[false]){
        movimientos.push({p:forma(spec,{espejo}).puertos[1],pieza:{r:spec.r,espejo}});
      }
    }
    const paso=mm||1,sectores=Math.max(1,floor(360/Math.max(grados,1)));
    const sector=a=>Math.round(gira(a)*sectores/360);
    const clave=(x,y,a)=>x+","+y+","+((a%sectores+sectores)%sectores);
    const niveles=[[{p:[0,0,0],camino:[]}]],indices=[];
    // Ambas mitades se expresan en su propio sistema de entrada.
    function ampliar(){
      const nivel=[],vistos=new Set();
      for(const e of niveles[niveles.length-1])for(const m of movimientos){
        const p=componer(e.p,m.p);
        const k=p.map(v=>Math.round(v*1e9)).join(",");
        if(vistos.has(k))continue;
        vistos.add(k);
        nivel.push({p,camino:e.camino.concat(m.pieza)});
      }
      niveles.push(nivel);
    }
    function indice(n){
      if(indices[n])return indices[n];
      const tabla=new Map();
      for(const e of niveles[n]){
        const [x,y,a]=e.p,k=clave(floor(x/paso),floor(y/paso),sector(a));
        if(!tabla.has(k))tabla.set(k,[]);
        tabla.get(k).push(e);
      }
      return indices[n]=tabla;
    }
    for(let total=0;total<=max;total++){
      const izq=floor(total/2),der=total-izq;
      while(niveles.length<=der)ampliar();
      const tabla=indice(der);
      let mejor=null,error=Infinity;
      for(const e of niveles[izq]){
        // Llevar la meta al final del prefijo conserva el error de posición.
        const q=componer(inversa(e.p),meta);
        const x=floor(q[0]/paso),y=floor(q[1]/paso),a=sector(q[2]);
        for(let i=x-1;i<=x+1;i++)for(let j=y-1;j<=y+1;j++){
          for(let k=a-1;k<=a+1;k++){
            const celda=tabla.get(clave(i,j,k));
            if(!celda)continue;
            for(const f of celda){
              const d=distancia(q,f.p),g=abs(gira(q[2]-f.p[2]));
              if(d>mm+1e-9||g>grados+1e-9)continue;
              const err=d*d+g*g;
              if(err<error){
                error=err;
                mejor=e.camino.concat(f.camino);
              }
            }
          }
        }
      }
      if(mejor)return mejor;
    }
    return null;
  }

  return {gira,componer,inversa,forma,colocar,uniones,grupo,cerrar};
})();
if(typeof module!=="undefined")module.exports=Trazado;
