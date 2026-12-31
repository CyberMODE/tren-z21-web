const Malla=(()=>{
  "use strict";

  const RAD=Math.PI/180, EPS=1e-6;
  const {sin,cos,hypot,atan2,atan,abs,min,max,round}=Math;

  // Transforma la geometría local al plano del tablero.
  function rutas(pieza,originales=false){
    const {p,f,z,R,foso,t}=pieza;
    const giro=p[2]*RAD, c=cos(giro), s=sin(giro);
    const salida=i=>giro+f.puertos[i][2]*RAD;
    const lista=[];

    function agrega(pts,a,b){
      const puntos=[], segmentos=[];
      let L=0;
      for(const [u,v] of pts){
        const x=p[0]+c*u-s*v, y=p[1]+s*u+c*v;
        const ant=puntos[puntos.length-1];
        if(ant){
          const dx=x-ant.x, dy=y-ant.y, d=hypot(dx,dy);
          if(d<EPS) continue;
          segmentos.push({x:ant.x,y:ant.y,dx:dx/d,dy:dy/d,d,inicio:L});
          L+=d;
        }
        puntos.push({x,y,d:L});
      }
      if(!segmentos.length) return;

      const za=z[a]??0, zb=b<0?za:(z[b]??za);
      const pendiente=(zb-za)/L;
      const entrada=salida(a)+Math.PI;
      const ult=segmentos[segmentos.length-1];
      const fin=b<0?atan2(ult.dy,ult.dx):salida(b);
      lista.push({puntos,segmentos,L,za,zb,pendiente,entrada,fin});
    }

    if(t==="p"&&!originales){
      const d=R-foso;
      if(d>EPS){
        f.puertos.forEach(([x,y,a],i)=>{
          const ang=a*RAD;
          agrega([[x,y],[x-d*cos(ang),y-d*sin(ang)]],i,-1);
        });
      }
    }else{
      for(const r of f.rutas) agrega(r.pts,r.a,r.b);
    }
    return lista;
  }

  // Localiza una distancia en la polilínea.
  function muestra(r,d){
    const seg=r.segmentos;
    let lo=0, hi=seg.length-1;
    while(lo<hi){
      const m=(lo+hi+1)>>1;
      if(seg[m].inicio<=d) lo=m;
      else hi=m-1;
    }
    const q=seg[lo], u=d-q.inicio;
    return {
      x:q.x+q.dx*u, y:q.y+q.dy*u,
      z:r.za+r.pendiente*d, a:atan2(q.dy,q.dx)
    };
  }

  function malla(){
    const pos=[], nor=[], idx=[];

    function triangulo(a,b,c){
      const ux=b[0]-a[0], uy=b[1]-a[1], uz=b[2]-a[2];
      const vx=c[0]-a[0], vy=c[1]-a[1], vz=c[2]-a[2];
      const nx=uy*vz-uz*vy, ny=uz*vx-ux*vz, nz=ux*vy-uy*vx;
      const d=hypot(nx,ny,nz);
      if(!(d>1e-12)||!Number.isFinite(d)) return;

      const i=pos.length/3;
      pos.push(...a,...b,...c);
      for(let j=0;j<3;j++) nor.push(nx/d,ny/d,nz/d);
      idx.push(i,i+1,i+2);
    }

    function cara(a,b,c,d){
      triangulo(a,b,c);
      triangulo(a,c,d);
    }

    function termina(){
      return {
        pos:new Float32Array(pos),
        nor:new Float32Array(nor),
        idx:new Uint32Array(idx)
      };
    }
    return {cara,termina};
  }

  // Vector lateral con inglete en los puntos interiores.
  function secciones(r){
    const {puntos,segmentos,entrada,fin,za,zb,pendiente}=r;
    return puntos.map(({x,y,d},i)=>{
      let lx,ly;
      if(i===0||i===puntos.length-1){
        const a=i===0?entrada:fin;
        lx=-sin(a);
        ly=cos(a);
      }else{
        const u=segmentos[i-1], v=segmentos[i];
        const k=1+u.dx*v.dx+u.dy*v.dy;
        if(k>1e-10){
          lx=-(u.dy+v.dy)/k;
          ly=(u.dx+v.dx)/k;
        }else{
          lx=-v.dy;
          ly=v.dx;
        }
      }
      const z=i===puntos.length-1?zb:za+pendiente*d;
      return {x,y,z,lx,ly};
    });
  }

  // Perfil ordenado desde la esquina inferior izquierda.
  function barre(m,secc,perfil){
    let anterior;
    for(const q of secc){
      const actual=perfil(q.z).map(([l,h])=>[
        Math.fround(q.x+q.lx*l),
        Math.fround(q.z+h),
        Math.fround(q.y+q.ly*l)
      ]);
      if(!anterior){
        m.cara(actual[3],actual[2],actual[1],actual[0]);
      }else{
        for(let i=0;i<4;i++){
          const j=(i+1)%4;
          m.cara(anterior[i],anterior[j],actual[j],actual[i]);
        }
      }
      anterior=actual;
    }
    if(anterior) m.cara(...anterior);
  }

  function rect(l,r,b,t){
    return [[l,b],[l,t],[r,t],[r,b]];
  }

  function crea(piezas){
    const balasto=malla(), carriles=malla(), losa=malla();
    const traviesas=[];
    const izq=rect(-5.3,-4.4,3.8,5.8);
    const der=rect(4.4,5.3,3.8,5.8);

    for(const pieza of piezas){
      const w=pieza.w/2, inicio=traviesas.length;
      const perfil=[[-w,0],[-w+3,3],[w-3,3],[w,0]];

      for(const r of rutas(pieza)){
        const secc=secciones(r);
        barre(balasto,secc,()=>perfil);
        barre(carriles,secc,()=>izq);
        barre(carriles,secc,()=>der);

        if(max(r.za,r.zb)>1){
          // Añade los cambios de pendiente de la cara inferior.
          const base=[];
          for(let i=0;i<secc.length;i++){
            const q=secc[i], p=secc[i-1];
            if(p){
              const cortes=p.z<q.z?[0,6]:[6,0];
              for(const z of cortes){
                if(z<=min(p.z,q.z)||z>=max(p.z,q.z)) continue;
                const t=(z-p.z)/(q.z-p.z);
                base.push({
                  x:p.x+(q.x-p.x)*t, y:p.y+(q.y-p.y)*t,z,
                  lx:p.lx+(q.lx-p.lx)*t, ly:p.ly+(q.ly-p.ly)*t
                });
              }
            }
            base.push(q);
          }
          barre(losa,base,z=>rect(-w-2,w+2,z<0?-6:-min(z,6),0));
        }

        const n=max(1,round(r.L/6)), pend=atan(r.pendiente);
        for(let i=0;i<n;i++){
          const q=muestra(r,(i+.5)*r.L/n);
          let libre=true;
          for(let j=inicio;j<traviesas.length;j++){
            const t=traviesas[j], dx=q.x-t[0], dy=q.y-t[2];
            if(dx*dx+dy*dy<16){
              libre=false;
              break;
            }
          }
          if(libre) traviesas.push([q.x,q.z+3.4,q.y,q.a,pend]);
        }
      }
    }
    return {
      balasto:balasto.termina(), carriles:carriles.termina(),
      losa:losa.termina(), traviesas
    };
  }

  function pilares(piezas,{paso=160,minimo=15}={}){
    const resultado=[], recorridos=[], rejilla=new Map();
    const celda=100;
    if(!(paso>0)||!Number.isFinite(paso)) paso=160;
    const separacion2=(.6*paso)**2;
    const clave=(i,j)=>i+","+j;
    const indice=x=>Math.floor(x/celda);

    // Indexa las cajas ampliadas de los segmentos originales.
    for(const pieza of piezas){
      const rr=rutas(pieza);
      recorridos.push(...rr);
      const originales=pieza.t==="p"?rutas(pieza,true):rr;
      const margen=pieza.w/2+12;
      const zmin=min(...pieza.z);
      for(const r of originales){
        for(const s of r.segmentos){
          const x2=s.x+s.dx*s.d, y2=s.y+s.dy*s.d;
          const i0=indice(min(s.x,x2)-margen);
          const i1=indice(max(s.x,x2)+margen);
          const j0=indice(min(s.y,y2)-margen);
          const j1=indice(max(s.y,y2)+margen);
          const obstaculo={s,zmin,r2:margen*margen};
          for(let i=i0;i<=i1;i++){
            for(let j=j0;j<=j1;j++){
              const k=clave(i,j);
              let lista=rejilla.get(k);
              if(!lista) rejilla.set(k,lista=[]);
              lista.push(obstaculo);
            }
          }
        }
      }
    }

    function despejado(x,y,alto){
      const lista=rejilla.get(clave(indice(x),indice(y)));
      if(!lista) return true;
      for(const {s,zmin,r2} of lista){
        if(zmin>=alto-6) continue;
        const dx=x-s.x, dy=y-s.y;
        const u=max(0,min(s.d,dx*s.dx+dy*s.dy));
        const ex=dx-u*s.dx, ey=dy-u*s.dy;
        if(ex*ex+ey*ey<r2) return false;
      }
      return true;
    }

    function cercano(x,y,alto){
      for(const p of resultado){
        if(abs(p.alto-alto)>=15) continue;
        const dx=x-p.x, dy=y-p.y;
        if(dx*dx+dy*dy<separacion2) return true;
      }
      return false;
    }

    function candidato(r,d){
      function prueba(u,central){
        const {x,y,z,a}=muestra(r,u), alto=z-6;
        if(z<minimo||alto<=0) return false;
        if(cercano(x,y,alto)) return central;
        if(!despejado(x,y,alto)) return false;
        resultado.push({x,y,alto,a});
        return true;
      }

      if(prueba(d,true)) return;
      for(let delta=10;delta<max(d,r.L-d)+10;delta+=10){
        if(d>delta-10&&prueba(max(0,d-delta),false)) return;
        if(r.L-d>delta-10&&prueba(min(r.L,d+delta),false)) return;
      }
    }

    for(const r of recorridos){
      if(max(r.za,r.zb)<minimo) continue;
      candidato(r,r.L/2);
      if(r.L>paso){
        for(let d=paso;d<r.L;d+=paso){
          if(abs(d-r.L/2)>EPS) candidato(r,d);
        }
      }
    }
    return resultado;
  }

  return {crea,pilares};
})();
if(typeof module!=="undefined")module.exports=Malla;
