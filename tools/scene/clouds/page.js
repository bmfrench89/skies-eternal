/* The made-up frame for render.js: a ship and three islands marched as distance fields, then the clouds' own
 * passes over it. The uniforms are written out here in the order of Params (real_clouds.cpp): when that
 * changes, so does `params` below. */
const SCENE=`
@group(0) @binding(0) var<uniform> p: Params;
@group(0) @binding(1) var<storage, read> st: State;
@group(0) @binding(2) var co: texture_storage_2d<rgba8unorm, write>;
@group(0) @binding(3) var dp: texture_storage_2d<r32float, write>;
@group(0) @binding(4) var nm: texture_storage_2d<rgba8unorm, write>;
fn box(q: vec3f, b: vec3f) -> f32 { let d=abs(q)-b; return length(max(d,vec3f(0.)))+min(max(d.x,max(d.y,d.z)),0.); }
fn hh(q: vec3f)->f32{ return fract(sin(dot(floor(q),vec3f(12.98,78.2,37.7)))*43758.5); }
const SHIP=vec3f(0.,8.,-105.);
fn ship(w: vec3f)->vec2f{ let q=w-SHIP;
 let taper=1.-0.45*smoothstep(-10.,-46.,q.z);
 var hull=box(q-vec3f(0.,-6.,0.),vec3f(11.*taper*(1.-0.35*smoothstep(0.,-12.,q.y)),6.,42.))-1.;
 var r=vec2f(hull,1.);
 let rail=min(box(q-vec3f(11.*taper,3.,0.),vec3f(.5,1.6,40.)),box(q-vec3f(-11.*taper,3.,0.),vec3f(.5,1.6,40.)));
 if(rail<r.x){r=vec2f(rail,2.);}
 let cab=box(q-vec3f(0.,5.,30.),vec3f(8.,5.,9.)); if(cab<r.x){r=vec2f(cab,3.);}
 let m1=max(length(q.xz-vec2f(0.,-12.))-.9,abs(q.y-22.)-24.); if(m1<r.x){r=vec2f(m1,2.);}
 let sail=box(q-vec3f(0.,26.,-13.-0.012*q.x*q.x*0.6),vec3f(19.,12.,.4)); if(sail*0.8<r.x){r=vec2f(sail*.8,4.);}
 return r;}
fn isl(w: vec3f)->f32{ var d=1e9; for(var i=0;i<3;i++){ let c=array<vec3f,3>(vec3f(900.,-160.,-2300.),vec3f(-1500.,-100.,-3800.),vec3f(-420.,-190.,-1300.))[i]; let q=(w-c); let y=q.y/ (260.-f32(i)*40.); d=min(d,(length(q*vec3f(1.,.8+.6*step(0.,-q.y),1.))-(230.+f32(i)*30.))*0.6 + 22.*sin(q.x*.021+f32(i))*sin(q.y*.03)*sin(q.z*.024)); } return d;}
fn mapd(w: vec3f)->vec2f{ var r=ship(w); let i=isl(w); if(i<r.x){r=vec2f(i,5.);} if(p.snow.y>1.5&&w.y+30.<r.x){r=vec2f(w.y+30.,6.);} if(p.wrap.x<0.){return r;} return r;}
@compute @workgroup_size(8,8) fn scene(@builtin(global_invocation_id) id: vec3u){
 if(id.x>=u32(p.size.x)||id.y>=u32(p.size.y)){return;}
 let uv=(vec2f(id.xy)+.5)/p.size.xy; let v=view_ray(uv); let d=normalize(to_world(v)); var t=4.; var m=vec2f(1.,0.); var hit=false;
 for(var i=0;i<150;i++){ m=mapd(p.cam.xyz+d*t); if(m.x<0.0008*t){hit=true;break;} t+=m.x*.85; if(t>9000.){break;} }
 if(!hit){ let u=d.y; var c=mix(vec3f(.62,.76,.92),vec3f(.25,.45,.8),clamp(u*1.5,0.,1.)); if(p.fog.x!=.55){c=p.fog.rgb;} textureStore(co,id.xy,vec4f(c,1.)); textureStore(dp,id.xy,vec4f(1.)); textureStore(nm,id.xy,vec4f(1.,.5,.5,0.)); return; }
 let w=p.cam.xyz+d*t; let e=0.002*t+.02;
 let n=normalize(vec3f(mapd(w+vec3f(e,0.,0.)).x-mapd(w-vec3f(e,0.,0.)).x,mapd(w+vec3f(0.,e,0.)).x-mapd(w-vec3f(0.,e,0.)).x,mapd(w+vec3f(0.,0.,e)).x-mapd(w-vec3f(0.,0.,e)).x));
 var a=vec3f(.5,.32,.2); let k=m.y; let q=w-SHIP;
 if(k<1.5){ a=mix(vec3f(.42,.26,.16),vec3f(.62,.45,.29),step(.8,n.y))*(.8+.2*hh(vec3f(q.x*.8,0.,q.z*.12))); } else if(k<2.5){a=vec3f(.35,.2,.12);} else if(k<3.5){a=vec3f(.7,.62,.5);} else if(k<4.5){a=vec3f(.92,.88,.78)*(.9+.1*hh(q*.25));} else if(k>5.5){a=vec3f(.82,.88,.9)+.1*sin(q.x*.03+2.*sin(q.z*.02))*sin(q.z*.05);} else {a=mix(vec3f(.5,.42,.34),vec3f(.35,.52,.25),smoothstep(.4,.8,n.y));}
 var c=a*(.45+.75*max(dot(n,p.sun.xyz),0.)); if(p.fog.x<.2){c*=.62;}
 let z=-dot(w-p.cam.xyz,p.row2.xyz)*-1.; let vd=t*-v.z;
 let fog=select(0.,1.-exp(-pow(max(t-420.,0.)/select(2600.,p.snow.z,p.snow.z>100.),2.)),k>4.5); c=mix(c,p.fog.rgb,fog);
 textureStore(co,id.xy,vec4f(c,1.));
 textureStore(dp,id.xy,vec4f(1.-p.depth.x+p.depth.y/vd));
 let vn=vec3f(dot(p.row0.xyz,n),dot(p.row1.xyz,n),dot(p.row2.xyz,n));
 textureStore(nm,id.xy,vec4f(vn*(1.-fog)*.5+.5,1.));
}`;
let dev,P={},noiseView,riftView,smp,S,canvas,ctx;
const half=x=>{const f=new Float32Array([x]),u=new Uint32Array(f.buffer)[0];const s=u>>>16&0x8000,e=(u>>>23&255)-112,m=u>>>13&1023;return e<=0?s:s|e<<10|m};
async function init(sh){S=sh;const a=await navigator.gpu.requestAdapter();dev=await a.requestDevice();
 dev.onuncapturederror=e=>{if(!window.err)console.log('GPUERR',e.error.message);window.err=1};
 const mk=async(code,n)=>{const m=dev.createShaderModule({code});const i=await m.getCompilationInfo();for(const x of i.messages)console.log(n,x.type,x.lineNum,x.message,code.split('\n')[x.lineNum-1]);return m};
 const cp=async(c,e,n)=>dev.createComputePipelineAsync({layout:'auto',compute:{module:await mk(c,n),entryPoint:e}});
 P.noise=await cp(sh.noise,'make_noise','noise');P.sky=await cp(sh.common+sh.sky,'sky_colour','sky');P.march=await cp('const Stormy = false;\nconst Lean = false;\n'+sh.common+sh.march,'march','march');P.stormy=await cp('const Stormy = true;\nconst Lean = false;\n'+sh.common+sh.march,'march','march, stormy');P.lean=await cp('const Stormy = true;\nconst Lean = true;\n'+sh.common+sh.march,'march','march, lean');P.smooth=await cp(sh.smooth,'smooth_clouds','smooth');P.scene=await cp(sh.common+SCENE,'scene','scene');
 const bl={color:{srcFactor:'one',dstFactor:'one-minus-src-alpha'},alpha:{srcFactor:'zero',dstFactor:'one'}};
 const rp=async(c,n)=>{const m=await mk(c,n);return dev.createRenderPipelineAsync({layout:'auto',vertex:{module:m,entryPoint:'vs'},fragment:{module:m,entryPoint:'fs',targets:[{format:'rgba8unorm',blend:bl}]},primitive:{topology:'triangle-list'}})};
 P.comp=await rp(sh.common+sh.comp,'comp');P.wx=await rp(sh.common+sh.wx,'wx');P.beams=await rp(sh.common+sh.beams,'beams');
 const nt=dev.createTexture({size:[128,128,128],dimension:'3d',format:'rgba8unorm',usage:12});noiseView=nt.createView();
 {const w=280,h=240,a=new Uint16Array(w*h*4);for(let y=0;y<h;y++)for(let x=0;x<w;x++){const X=(x+.5)*60,Z=(y+.5)*60;let b=2600;for(let i=0;i+1<sh.line.length;i++){const [x0,z0]=sh.line[i],[x1,z1]=sh.line[i+1];if(x0>1e8||x1>1e8)continue;const px=X-16800*Math.round((X-x0)/16800)-x0,pz=Z-14400*Math.round((Z-z0)/14400)-z0,dx=x1-x0,dz=z1-z0,k=Math.min(1,Math.max(0,(px*dx+pz*dz)/(dx*dx+dz*dz)));b=Math.min(b,Math.hypot(px-k*dx,pz-k*dz))}a[(y*w+x)*4]=half(b)}
  const t=dev.createTexture({size:[w,h],format:'rgba16float',usage:6});dev.queue.writeTexture({texture:t},a,{bytesPerRow:w*8},[w,h]);riftView=t.createView()}
 smp=dev.createSampler({addressModeU:'repeat',addressModeV:'repeat',addressModeW:'repeat',magFilter:'linear',minFilter:'linear'});
 const e=dev.createCommandEncoder(),q=e.beginComputePass();q.setPipeline(P.noise);q.setBindGroup(0,dev.createBindGroup({layout:P.noise.getBindGroupLayout(0),entries:[{binding:0,resource:noiseView}]}));q.dispatchWorkgroups(32,32,32);q.end();dev.queue.submit([e.finish()]);await dev.queue.onSubmittedWorkDone();
}
const D=Math.PI/180;
async function render(j,png){const W=j.w||960,H=j.h||540,TT=j.t||10;
 const f=1/Math.tan((j.fov||50)*D/2),N=5,F=60000;const yaw=(j.yaw||0)*D,pit=(j.pitch||0)*D;const cam=j.cam||[0,45,0];
 const R0=[Math.cos(yaw),0,-Math.sin(yaw)],fw=[-Math.sin(yaw)*Math.cos(pit),Math.sin(pit),-Math.cos(yaw)*Math.cos(pit)],R2=fw.map(x=>-x);
 const R1=[R2[1]*R0[2]-R2[2]*R0[1],R2[2]*R0[0]-R2[0]*R0[2],R2[0]*R0[1]-R2[1]*R0[0]];
 const sun=j.sun||[-.55,.35,-.76];const L=Math.hypot(...sun);
 const w=j.weather||{};const st=w.strikes||[];
 const sk=i=>st[i]?[...st[i].at,st[i].b,st[i].seed||3,-540,st[i].bolt===undefined?1:st[i].bolt,1100]:Array(8).fill(0);
 const storms=w.storms||[];const sm=i=>storms[i]||[0,0,0,0];
 const c=w.on?1:0;const T=Object.assign({cover:.35,deckcover:.82},j.tune||{});
 const params=new Float32Array([f*H/W,f,0,0,-N/(F-N),-F*N/(F-N),0,TT,W,H,...(j.handheld?[W*(j.lines||360)/H|0,(j.lines||360)|0]:[W/2|0,H/2|0]),...R0,1,...R1,0,...R2,0,...cam,99,0,1,0,F,...sun.map(x=>x/L),.8,...(j.sunc||[1,.9,.75]),.75,
 -2200,-420,T.deckcover,1,900,2300,T.cover,.8,4800,5,8400,12,j.handheld?28:56,j.handheld?4:5,30000,9000,1,1,.35,.02,4200,4800,8400,7200,1,1,1,0,1,j.low||0,0,j.breaks||0,...(j.fog||[.55,.7,.88]),1,...(j.disc||sun).map(x=>x/Math.hypot(...(j.disc||sun))),j.sunon||0,...(j.walls?[j.wc?j.wc[0]:0,j.wc?j.wc[1]:0,j.wallsend||2350,1]:[0,0,2350,0]),
 w.here||0,c,w.every||0,w.shafts===undefined?c:w.shafts,16800,14400,480,3600,...sm(0),...sm(1),...sm(2),...sk(0),...sk(1),...(j.night||[0,0,0,0]),...(j.rift||[0,0,0,0]),...(j.eyes||[[0,0,0,0],[0,0,0,0]]).flat(),...(j.snow||[0,0,0,0]),...(j.heat||[0,0,0,0]),...[0,1,2,3,4,5,6,7,8,9].flatMap(i=>(j.twisters||[])[i]||[0,0,0,0]),...(j.ceiling||[0,0,0,0])]);
 if(j.raw)params.set(j.raw);if(params.length!=188)throw 'len '+params.length;
 const U=(a)=>{const b=dev.createBuffer({size:a.byteLength,usage:72});dev.queue.writeBuffer(b,0,a);return b};
 const wt=dev.createTexture({size:[416,416],format:'rgba16float',usage:6});{const ha=half,a=new Uint16Array(416*416*4),c=j.wc||[0,0];for(let y=0;y<416;y++)for(let x=0;x<416;x++){const X=c[0]+((x+.5)/208-1)*6240,Z=c[1]+((y+.5)/208-1)*6240;let b=[400,0,0,400];for(const [x0,z0,x1,z1,lo,hi,dark] of (j.walls||[])){const dx=x1-x0,dz=z1-z0,k=Math.min(1,Math.max(0,((X-x0)*dx+(Z-z0)*dz)/(dx*dx+dz*dz))),d=Math.hypot(X-x0-k*dx,Z-z0-k*dz);if(dark&&j.rift)b[3]=Math.min(b[3],d);else if(d<b[0])b=[d,lo,hi,b[3]]}a.set([ha(b[0]),ha(b[1]),ha(b[2]),ha(b[3])],(y*416+x)*4)}
  dev.queue.writeTexture({texture:wt},a,{bytesPerRow:3328},[416,416])}
 const ub=U(params),sb=dev.createBuffer({size:64,usage:136});
 const tx=(w,h,fm,u=12)=>dev.createTexture({size:[w,h],format:fm,usage:u});
 const co=tx(W,H,'rgba8unorm',15),dp=tx(W,H,'r32float'),nm=tx(W,H,'rgba8unorm'),out=tx(W,H,'rgba8unorm',19);
 const soft=j.handheld||c,hs=j.handheld?(j.lines||360)/H:.5,march=c&&j.handheld&&!j.full&&!j.breaks&&!j.walls&&!j.rift?P.lean:c||j.stormy?P.stormy:P.march;const w2=W*hs|0,h2=H*hs|0,cl=tx(w2,h2,'rgba16float'),di=tx(w2,h2,'r32float'),be=tx(w2,h2,'rgba16float'),fr=tx(w2,h2,'rgba16float'),rc=tx(w2,h2,'rgba16float'),rb2=tx(w2,h2,'rgba16float');
 const V=t=>t.createView(),B=b=>({buffer:b});const bg=(p,es)=>dev.createBindGroup({layout:p.getBindGroupLayout(0),entries:Object.entries(es).map(([b,r])=>({binding:+b,resource:r}))});
 const e=dev.createCommandEncoder();let q=e.beginComputePass();
 const run=(p,g,x,y)=>{q.setPipeline(p);q.setBindGroup(0,g);q.dispatchWorkgroups(x,y||1)};
 run(P.scene,bg(P.scene,{0:B(ub),2:V(co),3:V(dp),4:V(nm)}),Math.ceil(W/8),Math.ceil(H/8));q.end();
 e.copyTextureToTexture({texture:co},{texture:out},[W,H]);q=e.beginComputePass();
 run(P.sky,bg(P.sky,{0:V(co),1:V(dp),2:B(ub),3:B(sb)}),1);
 run(march,bg(march,{0:V(dp),1:noiseView,2:smp,3:B(ub),4:B(sb),5:V(soft?rc:cl),6:V(di),7:V(nm),8:V(soft?rb2:be),9:V(fr),10:V(wt),11:riftView}),Math.ceil(w2/8),Math.ceil(h2/8));
 if(soft)run(P.smooth,bg(P.smooth,{0:V(rc),1:V(rb2),2:V(di),3:V(cl),4:V(be),5:V(fr)}),Math.ceil(w2/8),Math.ceil(h2/8));q.end();
 if(j.time){dev.queue.submit([e.finish()]);await dev.queue.onSubmittedWorkDone();const g=bg(march,{0:V(dp),1:noiseView,2:smp,3:B(ub),4:B(sb),5:V(soft?rc:cl),6:V(di),7:V(nm),8:V(soft?rb2:be),9:V(fr),10:V(wt),11:riftView});const ts=[];for(let k=0;k<j.time;k++){const e2=dev.createCommandEncoder(),q2=e2.beginComputePass();q2.setPipeline(march);q2.setBindGroup(0,g);q2.dispatchWorkgroups(Math.ceil(w2/8),Math.ceil(h2/8));q2.end();const s0=performance.now();dev.queue.submit([e2.finish()]);await dev.queue.onSubmittedWorkDone();ts.push(performance.now()-s0)}console.log('march ms',j.name,Math.round(Math.min(...ts)));return 'data:,'}
 const rp=e.beginRenderPass({colorAttachments:[{view:V(out),loadOp:'load',storeOp:'store'}]});
 rp.setPipeline(P.comp);rp.setBindGroup(0,bg(P.comp,{0:V(dp),1:V(cl),2:V(di),3:B(ub),4:B(sb),5:V(co),6:V(nm),7:V(be)}));rp.draw(3);
 if(j.beams){const b=new Float32Array(240);j.beams.forEach((x,i)=>{const l=Math.hypot(...x.axis);b.set([-1,-1,1,1,...x.lamp,x.length,...x.axis.map(v=>v/l),x.near,...x.colour,x.far,params[4],params[5],1,x.strength??1],i*20)});
  rp.setPipeline(P.beams);rp.setBindGroup(0,bg(P.beams,{0:V(dp),1:V(cl),2:B(ub),3:B(sb),4:B(U(b)),5:V(di),6:V(nm)}));rp.draw(6,j.beams.length);}
 const r=Object.assign({level:0,drops:3500,box:45,flash:0,fall:3.6,slant:.16,streak:.022,width:.0012,alpha:.24,splash:1,wet:1,vel:[0,0,0],map:1},w.rain||{});
 if(c){const fall=[r.slant*r.fall*r.box,-r.fall*r.box,.4*r.slant*r.fall*r.box];const dr=[1,2.2,4.8].flatMap((s,i)=>[...fall.map(x=>(x*(1+.13*i)*TT)%(2*r.box*s)),0]);
 const n=Math.floor(r.drops*Math.min(r.level,1));
 const rb=U(new Float32Array([r.level,n,r.box,r.flash,...fall,r.streak,...r.vel,r.map,...dr,r.splash,r.wet,r.width*r.box,r.alpha,TT,H/1080,r.snow||0,0]));
 rp.setPipeline(P.wx);rp.setBindGroup(0,bg(P.wx,{0:V(dp),1:V(nm),2:B(ub),3:B(sb),4:B(rb),5:V(fr)}));rp.draw(6,121+n*3);}
 rp.end();const bpr=Math.ceil(W*4/256)*256;const rd=dev.createBuffer({size:bpr*H,usage:9});e.copyTextureToBuffer({texture:out},{buffer:rd,bytesPerRow:bpr},[W,H]);dev.queue.submit([e.finish()]);await rd.mapAsync(1);
 const src=new Uint8Array(rd.getMappedRange()),im=new ImageData(W,H);for(let y=0;y<H;y++)im.data.set(src.subarray(y*bpr,y*bpr+W*4),y*W*4);
 const cv=document.createElement('canvas');cv.width=W;cv.height=H;cv.getContext('2d').putImageData(im,0,0);[co,dp,nm,out,cl,di,be,fr,rc,rb2,ub,sb].forEach(x=>x.destroy());return png?cv.toDataURL('image/png'):cv.toDataURL('image/jpeg',.92)}
