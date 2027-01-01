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
 P.noise=await cp(sh.noise,'make_noise','noise');P.halve=await cp(sh.halve,'halve','noise, halved');P.sky=await cp(sh.common+sh.sky,'sky_colour','sky');P.march=await cp('const Stormy = false;\nconst Lean = false;\n'+sh.common+sh.march,'march','march');P.stormy=await cp('const Stormy = true;\nconst Lean = false;\n'+sh.common+sh.march,'march','march, stormy');P.lean=await cp('const Stormy = true;\nconst Lean = true;\n'+sh.common+sh.march,'march','march, lean');P.leanTwist=await cp('const Stormy = true;\nconst Lean = true;\n'+sh.common+sh.tornado,'march','march, lean with tornadoes');P.cards=await cp('const Stormy = true;\nconst Lean = true;\n'+sh.common+sh.tornado+sh.cards,'draw_cards','cards');P.carded=await cp('const Stormy = true;\nconst Lean = true;\n'+sh.common+sh.carded,'march','march, carded');P.storms=await cp('const Stormy = true;\nconst Lean = false;\n'+sh.common+sh.march,'map_storms','storm map');P.fill=await cp(sh.common+sh.resolve,'fill_in','resolve');P.smooth=await cp(sh.smooth,'smooth_clouds','smooth');P.scene=await cp(sh.common+SCENE,'scene','scene');
 const bl={color:{srcFactor:'one',dstFactor:'one-minus-src-alpha'},alpha:{srcFactor:'zero',dstFactor:'one'}};
 const F=2,VF=3,T=(b,v,t)=>({binding:b,visibility:v,texture:{sampleType:t}}),compLayout=dev.createPipelineLayout({bindGroupLayouts:[dev.createBindGroupLayout({entries:[T(0,F,'unfilterable-float'),T(1,VF,'float'),T(2,VF,'unfilterable-float'),{binding:3,visibility:VF,buffer:{type:'uniform'}},{binding:4,visibility:VF,buffer:{type:'uniform'}},T(5,F,'float'),T(6,F,'float'),T(7,F,'float'),{binding:8,visibility:F,sampler:{type:'non-filtering'}},{binding:9,visibility:F,sampler:{type:'filtering'}}]})]});
 const rp=async(c,n,layout='auto',depth=null)=>{const m=await mk(c,n);return dev.createRenderPipelineAsync({layout,vertex:{module:m,entryPoint:'vs'},fragment:{module:m,entryPoint:'fs',targets:[{format:'rgba8unorm',blend:bl}]},primitive:{topology:'triangle-list'},...(depth?{depthStencil:{format:'depth32float',depthWriteEnabled:false,depthCompare:depth}}:{})})};
 P.comp=await rp('const Plain = false;\nconst Sunless = false;\nconst Open = false;\nconst Near = false;\nconst Beyond = false;\n'+sh.common+sh.comp,'comp',compLayout);P.plain=await rp('const Plain = true;\nconst Sunless = false;\nconst Open = false;\nconst Near = false;\nconst Beyond = false;\n'+sh.common+sh.comp,'comp, plain',compLayout);P.sunless=await rp('const Plain = true;\nconst Sunless = true;\nconst Open = false;\nconst Near = false;\nconst Beyond = false;\n'+sh.common+sh.comp,'comp, sunless',compLayout);
 // The open sky apart from what stands before it (the game's Split); the pictures' depth is not reversed.
 for(const [n,sun] of [['plain','false'],['sunless','true']]){const c=(o,part)=>`const Plain = true;\nconst Sunless = ${sun};\nconst Open = ${o};\nconst Near = ${part=='near'};\nconst Beyond = ${part=='beyond'};\n`+sh.common+sh.comp;P[n].rest=await rp(c(false),n+', before the sky',compLayout,'greater');P[n].sky=await rp(c(true),n+', open sky',compLayout,'less-equal');
  P[n].near=await rp(c(false,'near'),n+', near',compLayout,'greater');P[n].beyond=await rp(c(false,'beyond'),n+', beyond',compLayout,'less-equal');}
 P.depth=await dev.createRenderPipelineAsync({layout:'auto',vertex:{module:P.dm=await mk('@group(0) @binding(0) var t: texture_2d<f32>; @vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return vec4f(f32(i & 1u) * 4.0 - 1.0, f32(i >> 1u) * 4.0 - 1.0, 0.0, 1.0); } @fragment fn fs(@builtin(position) at: vec4f) -> @builtin(frag_depth) f32 { return textureLoad(t, vec2i(at.xy), 0).r; }','depth'),entryPoint:'vs'},fragment:{module:P.dm,entryPoint:'fs',targets:[]},primitive:{topology:'triangle-list'},depthStencil:{format:'depth32float',depthWriteEnabled:true,depthCompare:'always'}});
 const B3=(b,t)=>({binding:b,visibility:3,buffer:{type:t}});P.wxLayout=dev.createBindGroupLayout({entries:[T(0,F,'unfilterable-float'),T(1,F,'unfilterable-float'),B3(2,'uniform'),B3(3,'read-only-storage'),B3(4,'uniform'),T(5,F,'unfilterable-float')]});P.wxs=[];for(let k=0;k<4;k++)P.wxs[k]=await rp(`const Sort = ${k}u;\n`+sh.common+sh.wx,'wx '+k,dev.createPipelineLayout({bindGroupLayouts:[P.wxLayout]}),['greater-equal',null,'less-equal',null][k]);P.beams=await rp(sh.common+sh.beams,'beams');
 const nt=dev.createTexture({size:[128,128,128],dimension:'3d',format:'rgba8unorm',usage:12,mipLevelCount:5});noiseView=nt.createView();const nl=k=>nt.createView({baseMipLevel:k,mipLevelCount:1});
 {const w=280,h=240,a=new Uint16Array(w*h*4);for(let y=0;y<h;y++)for(let x=0;x<w;x++){const X=(x+.5)*60,Z=(y+.5)*60;let b=2600;for(let i=0;i+1<sh.line.length;i++){const [x0,z0]=sh.line[i],[x1,z1]=sh.line[i+1];if(x0>1e8||x1>1e8)continue;const px=X-16800*Math.round((X-x0)/16800)-x0,pz=Z-14400*Math.round((Z-z0)/14400)-z0,dx=x1-x0,dz=z1-z0,k=Math.min(1,Math.max(0,(px*dx+pz*dz)/(dx*dx+dz*dz)));b=Math.min(b,Math.hypot(px-k*dx,pz-k*dz))}a[(y*w+x)*4]=half(b)}
  const t=dev.createTexture({size:[w,h],format:'rgba16float',usage:6});dev.queue.writeTexture({texture:t},a,{bytesPerRow:w*8},[w,h]);riftView=t.createView()}
 smp=dev.createSampler({addressModeU:'repeat',addressModeV:'repeat',addressModeW:'repeat',magFilter:'linear',minFilter:'linear'});
 const e=dev.createCommandEncoder(),q=e.beginComputePass();q.setPipeline(P.noise);q.setBindGroup(0,dev.createBindGroup({layout:P.noise.getBindGroupLayout(0),entries:[{binding:0,resource:nl(0)}]}));q.dispatchWorkgroups(32,32,32);q.setPipeline(P.halve);for(let k=1;k<5;k++){q.setBindGroup(0,dev.createBindGroup({layout:P.halve.getBindGroupLayout(0),entries:[{binding:0,resource:nl(k)},{binding:1,resource:nl(k-1)}]}));const g=32>>k;q.dispatchWorkgroups(g,g,g)}q.end();dev.queue.submit([e.finish()]);await dev.queue.onSubmittedWorkDone();
}
const D=Math.PI/180;
/* A job with `seq` {n, step, yaw, pitch, flash: lightning in the last only} is the last of n pictures, 1/60 s apart, whose camera moves and turns by that much from one to the
 * next; with `share` 2 or 4 each marches that part of its samples and has the rest from the one before (ResolveShader), and `grain` is the tunable's. */
let Past=null;
async function render(j,png){Past=null;const q=j.seq;if(!q)return draw(j,png);let url;
 for(let k=(j.share||1)>1?0:q.n-1;k<q.n;k++){const b=q.n-1-k;url=await draw({...j,cam:(j.cam||[0,45,0]).map((x,i)=>x-b*(q.step||[0,0,0])[i]),yaw:(j.yaw||0)-b*(q.yaw||0),pitch:(j.pitch||0)-b*(q.pitch||0),t:(j.t||10)-b/60,turn:k,early:b>0,...(q.flash&&b>0?{weather:{...j.weather,strikes:[]}}:{})},png)}
 return url}
async function draw(j,png){const share=j.share||1,turn=share==2?[2,1,(j.turn||0)&1,0]:share==4?[2,2,...[[0,0],[1,1],[1,0],[0,1]][(j.turn||0)&3]]:[1,1,0,0];const W=j.w||960,H=j.h||540,TT=j.t||10;
 const f=1/Math.tan((j.fov||50)*D/2),N=5,F=60000;const yaw=(j.yaw||0)*D,pit=(j.pitch||0)*D;const cam=j.cam||[0,45,0];
 const R0=[Math.cos(yaw),0,-Math.sin(yaw)],fw=[-Math.sin(yaw)*Math.cos(pit),Math.sin(pit),-Math.cos(yaw)*Math.cos(pit)],R2=fw.map(x=>-x);
 const R1=[R2[1]*R0[2]-R2[2]*R0[1],R2[2]*R0[0]-R2[0]*R0[2],R2[0]*R0[1]-R2[1]*R0[0]];
 const sun=j.sun||[-.55,.35,-.76];const L=Math.hypot(...sun);
 const w=j.weather||{};const st=w.strikes||[];
 const sk=i=>st[i]?[...st[i].at,st[i].b,st[i].seed||3,-540,st[i].bolt===undefined?1:st[i].bolt,1100]:Array(8).fill(0);
 const storms=w.storms||[];const sm=i=>storms[i]||[0,0,0,0];
 const c=w.on?1:0;const T=Object.assign({cover:.35,deckcover:.82},j.tune||{});
 const params=new Float32Array([f*H/W,f,0,0,-N/(F-N),-F*N/(F-N),0,TT,W,H,...(j.handheld?[W*(j.lines||360)/H|0,(j.lines||360)|0]:[W/2|0,H/2|0]),...R0,1,...R1,0,...R2,0,...cam,99,0,1,0,F,...sun.map(x=>x/L),.8,...(j.sunc||[1,.9,.75]),.75,
 -2200,-420,T.deckcover,1,900,2300,T.cover,.8,4800,5,8400,12,j.handheld?28:56,j.handheld?4:5,30000,9000,1,1,.35,.02,4200,4800,8400,7200,1,1,1,0,1,j.low||0,0,j.breaks||0,...(j.fog||[.55,.7,.88]),1,...(j.disc||sun).map(x=>x/Math.hypot(...(j.disc||sun))),j.sunon||0,...(j.walls?[j.wc?j.wc[0]:0,j.wc?j.wc[1]:0,j.wallsend||2350,1]:[0,0,2350,0]),...turn,
 w.here||0,c,w.every||0,w.shafts===undefined?c:w.shafts,16800,14400,480,3600,...sm(0),...sm(1),...sm(2),...sk(0),...sk(1),...(j.night||[0,0,0,0]),...(j.rift||[0,0,0,0]),...(j.eyes||[[0,0,0,0],[0,0,0,0]]).flat(),...(j.snow||[0,0,0,0]),...(j.heat||[0,0,0,0]),...[0,1,2,3,4,5,6,7,8,9].flatMap(i=>(j.twisters||[])[i]||[0,0,0,0]),...(j.ceiling||[0,0,0,0])]);
 if(j.raw){params.set(j.raw.slice(0,84));params.set(j.raw.slice(j.raw.length-104),88)}if(params.length!=192)throw 'len '+params.length;
 const U=(a)=>{const b=dev.createBuffer({size:a.byteLength,usage:72});dev.queue.writeBuffer(b,0,a);return b};
 const wt=dev.createTexture({size:[416,416],format:'rgba16float',usage:6});{const ha=half,a=new Uint16Array(416*416*4),c=j.wc||[0,0];for(let y=0;y<416;y++)for(let x=0;x<416;x++){const X=c[0]+((x+.5)/208-1)*6240,Z=c[1]+((y+.5)/208-1)*6240;let b=[400,0,0,400];for(const [x0,z0,x1,z1,lo,hi,dark] of (j.walls||[])){const dx=x1-x0,dz=z1-z0,k=Math.min(1,Math.max(0,((X-x0)*dx+(Z-z0)*dz)/(dx*dx+dz*dz))),d=Math.hypot(X-x0-k*dx,Z-z0-k*dz);if(dark&&j.rift)b[3]=Math.min(b[3],d);else if(d<b[0])b=[d,lo,hi,b[3]]}a.set([ha(b[0]),ha(b[1]),ha(b[2]),ha(b[3])],(y*416+x)*4)}
  dev.queue.writeTexture({texture:wt},a,{bytesPerRow:3328},[416,416])}
 const ub=U(params),sb=dev.createBuffer({size:64,usage:200});
 const tx=(w,h,fm,u=12)=>dev.createTexture({size:[w,h],format:fm,usage:u});
 const co=tx(W,H,'rgba8unorm',15),dp=tx(W,H,'r32float'),nm=tx(W,H,'rgba8unorm'),out=tx(W,H,'rgba8unorm',19);
 const soft=j.handheld||c,hs=j.handheld?(j.lines||360)/H:.5,march=c&&j.handheld&&!j.full&&!j.breaks&&!j.walls&&!j.rift?(j.ceiling&&j.ceiling[3]>0?j.onemarch?P.leanTwist:P.carded:P.lean):c||j.stormy?P.stormy:P.march;const w2=W*hs|0,h2=H*hs|0,cl=tx(w2,h2,'rgba16float'),di=tx(w2,h2,'r32float'),be=tx(w2,h2,'rgba16float'),fr=tx(w2,h2,'rgba16float'),sm2=tx(512,512,'rgba16float'),rc=tx(w2,h2,'rgba16float'),rb2=tx(w2,h2,'rgba16float');
 const V=t=>t.createView(),B=b=>({buffer:b});const bg=(p,es)=>dev.createBindGroup({layout:p.getBindGroupLayout(0),entries:Object.entries(es).map(([b,r])=>({binding:+b,resource:r}))});
 const e=dev.createCommandEncoder();let q=e.beginComputePass();
 const run=(p,g,x,y)=>{q.setPipeline(p);q.setBindGroup(0,g);q.dispatchWorkgroups(x,y||1)};
 run(P.scene,bg(P.scene,{0:B(ub),2:V(co),3:V(dp),4:V(nm)}),Math.ceil(W/8),Math.ceil(H/8));q.end();
 e.copyTextureToTexture({texture:co},{texture:out},[W,H]);q=e.beginComputePass();
 run(P.sky,bg(P.sky,{0:V(co),1:V(dp),2:B(ub),3:B(sb)}),1);
 if(march!==P.march)run(P.storms,bg(P.storms,{2:smp,3:B(ub),11:riftView,13:V(sm2)}),64,64);
 const part=share>1,m4=part?['rgba16float','rgba16float','r32float','rgba16float'].map(f=>tx(w2,h2,f)):null; // the marched samples alone
 const cc=tx(w2,h2,'rgba16float'),ca=tx(w2,h2,'rgba16float');if(march===P.carded)run(P.cards,bg(P.cards,{0:V(dp),1:noiseView,2:smp,3:B(ub),4:B(sb),5:V(cc),7:V(nm),9:V(ca),11:riftView}),Math.ceil(w2/turn[0]/8),Math.ceil(h2/turn[1]/8));
 const own=march===P.leanTwist?{10:V(wt)}:march===P.carded?{10:V(cc),12:V(ca)}:{10:V(wt),12:V(sm2)};
 run(march,bg(march,{0:V(dp),1:noiseView,2:smp,3:B(ub),4:B(sb),5:V(part?m4[0]:soft?rc:cl),6:V(part?m4[2]:di),7:V(nm),8:V(part?m4[1]:soft?rb2:be),9:V(part?m4[3]:fr),11:riftView,...own}),Math.ceil(w2/turn[0]/8),Math.ceil(h2/turn[1]/8));
 if(part){const now=new Float32Array([...params.slice(0,4),...params.slice(12,15),1,...params.slice(16,19),0,...params.slice(20,23),0,...params.slice(24,27),0]);const was=Past?Past.cam.slice():now.slice();was[7]=Past?1:0;was[11]=j.grain??(j.handheld?-1:1);
  const o=Past?Past.t:m4,t=[soft?rc:cl,soft?rb2:be,di,fr];
  run(P.fill,bg(P.fill,{0:V(dp),1:V(nm),2:B(ub),3:B(U(was)),4:V(m4[0]),5:V(m4[1]),6:V(m4[2]),7:V(m4[3]),8:V(o[0]),9:V(o[1]),10:V(o[2]),11:V(t[0]),12:V(t[1]),13:V(t[2]),14:V(t[3])}),Math.ceil(w2/8),Math.ceil(h2/8));
  Past={t,cam:now}}
 if(j.early){q.end();dev.queue.submit([e.finish()]);await dev.queue.onSubmittedWorkDone();return}

 if(soft)run(P.smooth,bg(P.smooth,{0:V(rc),1:V(rb2),2:V(di),3:V(cl),4:V(be),5:V(fr)}),Math.ceil(w2/8),Math.ceil(h2/8));q.end();
 if(j.time){dev.queue.submit([e.finish()]);await dev.queue.onSubmittedWorkDone();const g=bg(march,{0:V(dp),1:noiseView,2:smp,3:B(ub),4:B(sb),5:V(soft?rc:cl),6:V(di),7:V(nm),8:V(soft?rb2:be),9:V(fr),11:riftView,...own});const ts=[];for(let k=0;k<j.time;k++){const e2=dev.createCommandEncoder(),q2=e2.beginComputePass();q2.setPipeline(march);q2.setBindGroup(0,g);q2.dispatchWorkgroups(Math.ceil(w2/8),Math.ceil(h2/8));q2.end();const s0=performance.now();dev.queue.submit([e2.finish()]);await dev.queue.onSubmittedWorkDone();ts.push(performance.now()-s0)}console.log('march ms',j.name,Math.round(Math.min(...ts)));return 'data:,'}
 if(j.repeat){dev.queue.submit([e.finish()]);await again(j,march,{0:V(dp),1:noiseView,2:smp,3:B(ub),4:B(sb),7:V(nm),11:riftView,...own},w2,h2,turn,bg,tx,V,B);return 'data:,'}

 const pass=d=>e.beginRenderPass({colorAttachments:[{view:V(out),loadOp:'load',storeOp:'store'}],...(d?{depthStencilAttachment:{view:V(d),depthLoadOp:'load',depthStoreOp:'store'}}:{})});
 const comp=params[23]<=0&&params[140]<=0&&params[143]<=0&&params[144]<=0&&!j.unplain?params[89]>.5&&params[79]*(1-params[88])<=.001&&params[111]<=0&&params[119]<=0&&!j.sunny?P.sunless:P.plain:P.comp;const parts=comp.sky&&!j.whole;let ds=null,rp;
 {ds=dev.createTexture({size:[W,H],format:'depth32float',usage:16});const d=e.beginRenderPass({colorAttachments:[],depthStencilAttachment:{view:V(ds),depthClearValue:1,depthLoadOp:'clear',depthStoreOp:'store'}});d.setPipeline(P.depth);d.setBindGroup(0,bg(P.depth,{0:V(dp)}));d.draw(3);d.end()}
 rp=pass(parts?ds:null);if(!(parts&&j.near))rp.setPipeline(parts?comp.rest:comp);rp.setBindGroup(0,bg(comp,{0:V(dp),1:V(cl),2:V(di),3:B(ub),4:B(sb),5:V(co),6:V(nm),7:V(be),8:dev.createSampler(),9:dev.createSampler({magFilter:'linear',minFilter:'linear'})}));if(parts&&j.near){const z=1-params[4]+params[5]/j.near;rp.setViewport(0,0,W,H,z,z);for(const q of [comp.near,comp.beyond]){rp.setPipeline(q);rp.draw(3)}rp.setViewport(0,0,W,H,0,1)}else rp.draw(3);if(parts){rp.setPipeline(comp.sky);rp.draw(3)}
 if(parts){rp.end();rp=pass(null)}
 if(j.beams){const b=new Float32Array(240);j.beams.forEach((x,i)=>{const l=Math.hypot(...x.axis);b.set([-1,-1,1,1,...x.lamp,x.length,...x.axis.map(v=>v/l),x.near,...x.colour,x.far,params[4],params[5],1,x.strength??1],i*20)});
  rp.setPipeline(P.beams);rp.setBindGroup(0,bg(P.beams,{0:V(dp),1:V(cl),2:B(ub),3:B(sb),4:B(U(b)),5:V(di),6:V(nm)}));rp.draw(6,j.beams.length);}
 const r=Object.assign({level:0,drops:3500,box:45,flash:0,fall:3.6,slant:.16,streak:.022,width:.0012,alpha:.24,splash:1,wet:1,vel:[0,0,0],map:1},w.rain||{});
 if(c){const fall=[r.slant*r.fall*r.box,-r.fall*r.box,.4*r.slant*r.fall*r.box];const dr=[1,2.2,4.8].flatMap((s,i)=>[...fall.map(x=>(x*(1+.13*i)*TT)%(2*r.box*s)),0]);
 const n=Math.floor(r.drops*Math.min(r.level,1));
 const rb=U(new Float32Array([r.level,n,r.box,r.flash,...fall,r.streak,...r.vel,r.map,...dr,r.splash,r.wet,r.width*r.box,r.alpha,TT,H/1080,r.snow||0,0]));
 const own=!(r.snow>0)&&!j.unsorted;for(const [k,first,count] of own?[[0,0,1],[1,1,120],[2,121,n*3]]:[[3,0,121+n*3]]){const q=P.wxs[k];rp.end();rp=pass(k%2?null:ds);rp.setPipeline(q);const all={0:V(dp),1:V(nm),2:B(ub),3:B(sb),4:B(rb),5:V(fr)};
  rp.setBindGroup(0,dev.createBindGroup({layout:P.wxLayout,entries:Object.entries(all).map(([binding,resource])=>({binding:+binding,resource}))}));rp.draw(6,count,0,first)}}
 rp.end();const bpr=Math.ceil(W*4/256)*256;const rd=dev.createBuffer({size:bpr*H,usage:9});e.copyTextureToBuffer({texture:out},{buffer:rd,bytesPerRow:bpr},[W,H]);dev.queue.submit([e.finish()]);await rd.mapAsync(1);
 const src=new Uint8Array(rd.getMappedRange()),im=new ImageData(W,H);for(let y=0;y<H;y++)im.data.set(src.subarray(y*bpr,y*bpr+W*4),y*W*4);
 const cv=document.createElement('canvas');cv.width=W;cv.height=H;cv.getContext('2d').putImageData(im,0,0);[co,dp,nm,out,cl,di,be,fr,rc,rb2,ub,sb].forEach(x=>x.destroy());return png?cv.toDataURL('image/png'):cv.toDataURL('image/jpeg',.92)}

/* A job with `repeat` marches one and the same picture that many times and tells every sample that ever comes out another than the first time.
 * For a real GPU (render.js --gpu): in the game on a Mac a block of 32 samples was wrong once in some hundred pictures (2026-12-29). */
const SAME=`
struct Found { count: atomic<u32>, behinds: atomic<u32>, dists: atomic<u32>, fronts: atomic<u32>, at: array<vec4u, 256>, got: array<vec4f, 256>, want: array<vec4f, 256>, bgot: array<vec4f, 256>, bwant: array<vec4f, 256> };
@group(0) @binding(0) var first: texture_2d<f32>;
@group(0) @binding(1) var now: texture_2d<f32>;
@group(0) @binding(2) var<storage, read_write> found: Found;
@group(0) @binding(3) var<uniform> nth: vec4u;
@group(0) @binding(4) var firstb: texture_2d<f32>;
@group(0) @binding(5) var nowb: texture_2d<f32>;
@group(0) @binding(6) var firstd: texture_2d<f32>;
@group(0) @binding(7) var nowd: texture_2d<f32>;
@group(0) @binding(8) var firstf: texture_2d<f32>;
@group(0) @binding(9) var nowf: texture_2d<f32>;
@compute @workgroup_size(8,8) fn same(@builtin(global_invocation_id) id: vec3u){
 if(any(id.xy>=textureDimensions(now))){return;}
 let a=textureLoad(first,id.xy,0); let b=textureLoad(now,id.xy,0);
 let ba=textureLoad(firstb,id.xy,0); let bb=textureLoad(nowb,id.xy,0); let da=textureLoad(firstd,id.xy,0).r; let db=textureLoad(nowd,id.xy,0).r;
 let x=any(bitcast<vec4u>(a)!=bitcast<vec4u>(b)); let y=any(bitcast<vec4u>(ba)!=bitcast<vec4u>(bb)); let z=bitcast<u32>(da)!=bitcast<u32>(db);
 let g=any(bitcast<vec4u>(textureLoad(firstf,id.xy,0))!=bitcast<vec4u>(textureLoad(nowf,id.xy,0))); if(g){atomicAdd(&found.fronts,1u);}
 if(y){atomicAdd(&found.behinds,1u);} if(z){atomicAdd(&found.dists,1u);}
 if(x||y||z||g){ let i=atomicAdd(&found.count,1u); if(i<256u){found.at[i]=vec4u(id.xy,nth.x,u32(x)+2u*u32(y)+4u*u32(z)+8u*u32(g));found.got[i]=b;found.want[i]=a;found.bgot[i]=bb;found.bwant[i]=ba;} }
}`;
const WIPE=`
@group(0) @binding(0) var a: texture_storage_2d<rgba16float, write>;
@group(0) @binding(1) var b: texture_storage_2d<rgba16float, write>;
@group(0) @binding(2) var c: texture_storage_2d<r32float, write>;
@group(0) @binding(3) var d: texture_storage_2d<rgba16float, write>;
@compute @workgroup_size(8,8) fn wipe(@builtin(global_invocation_id) id: vec3u){ textureStore(a,id.xy,vec4f(7.)); textureStore(b,id.xy,vec4f(7.)); textureStore(c,id.xy,vec4f(7.)); textureStore(d,id.xy,vec4f(7.)); }`;
const MOST=`
@group(0) @binding(0) var a: texture_2d<f32>;
@group(0) @binding(1) var b: texture_2d<f32>;
@group(0) @binding(2) var c: texture_2d<f32>;
@group(0) @binding(3) var o: texture_storage_2d<FORMAT, write>;
@compute @workgroup_size(8,8) fn most(@builtin(global_invocation_id) id: vec3u){ let x=textureLoad(a,id.xy,0); let same=all(bitcast<vec4u>(x)==bitcast<vec4u>(textureLoad(b,id.xy,0))); if(same){textureStore(o,id.xy,x);}else{let y=textureLoad(b,id.xy,0);let z=textureLoad(c,id.xy,0);textureStore(o,id.xy,select(x,z,all(bitcast<vec4u>(y)==bitcast<vec4u>(z))));} }`;
async function again(j,march,inputs,w,h,turn,bg,tx,V,B){
 const m=dev.createShaderModule({code:SAME}),p=await dev.createComputePipelineAsync({layout:'auto',compute:{module:m,entryPoint:'same'}});
 const set=()=>['rgba16float','r32float','rgba16float','rgba16float'].map(f=>tx(w,h,f)),a=set(),b=set();
 const wp=await dev.createComputePipelineAsync({layout:'auto',compute:{module:dev.createShaderModule({code:WIPE}),entryPoint:'wipe'}}),size=16+256*80,found=dev.createBuffer({size,usage:132}),read=dev.createBuffer({size,usage:9});
 const group=t=>bg(march,{...inputs,5:V(t[0]),6:V(t[1]),8:V(t[2]),9:V(t[3])}),ga=group(a),gb=group(b),wg=t=>bg(wp,{0:V(t[0]),1:V(t[2]),2:V(t[1]),3:V(t[3])}),wa=wg(a),wb=wg(b);
 const gx=Math.ceil(w/turn[0]/8),gy=Math.ceil(h/turn[1]/8),from=performance.now();
 // what is right: what two of three marches agree on
 {const three=[set(),set(),set()],e=dev.createCommandEncoder(),q=e.beginComputePass(),F=['rgba16float','r32float','rgba16float','rgba16float'],mp=[];for(const f of ['rgba16float','r32float'])mp[f]=await dev.createComputePipelineAsync({layout:'auto',compute:{module:dev.createShaderModule({code:MOST.replace('FORMAT',f)}),entryPoint:'most'}});
  const all=[Math.ceil(w/8),Math.ceil(h/8)];for(const t of three){q.setPipeline(wp);q.setBindGroup(0,wg(t));q.dispatchWorkgroups(...all);q.setPipeline(march);q.setBindGroup(0,group(t));q.dispatchWorkgroups(gx,gy)}
  F.forEach((f,i)=>{q.setPipeline(mp[f]);q.setBindGroup(0,bg(mp[f],{0:V(three[0][i]),1:V(three[1][i]),2:V(three[2][i]),3:V(a[i])}));q.dispatchWorkgroups(...all)});q.end();dev.queue.submit([e.finish()]);await dev.queue.onSubmittedWorkDone()}
 for(let n=1;n<=j.repeat;n++){const nb=dev.createBuffer({size:16,usage:72});dev.queue.writeBuffer(nb,0,new Uint32Array([n,0,0,0]));
  const e=dev.createCommandEncoder(),q=e.beginComputePass();q.setPipeline(wp);q.setBindGroup(0,n?wb:wa);q.dispatchWorkgroups(Math.ceil(w/8),Math.ceil(h/8));q.setPipeline(march);q.setBindGroup(0,n?gb:ga);q.dispatchWorkgroups(gx,gy);
  if(n){q.setPipeline(p);q.setBindGroup(0,bg(p,{0:V(a[0]),1:V(b[0]),2:B(found),3:B(nb),4:V(a[2]),5:V(b[2]),6:V(a[1]),7:V(b[1]),8:V(a[3]),9:V(b[3])}));q.dispatchWorkgroups(Math.ceil(w/8),Math.ceil(h/8));}
  q.end();dev.queue.submit([e.finish()]);await dev.queue.onSubmittedWorkDone();nb.destroy()}
 const e=dev.createCommandEncoder();e.copyBufferToBuffer(found,0,read,0,size);dev.queue.submit([e.finish()]);await read.mapAsync(1);
 const u=new Uint32Array(read.getMappedRange()),f=new Float32Array(u.buffer),n=Math.min(u[0],256);
 console.log('again',j.name,j.repeat,'pictures of',w+'x'+h,((performance.now()-from)/j.repeat).toFixed(1),'ms each; other samples:',u[0],'of them in behind',u[1],'in distance',u[2],'in front',u[3]);
 const of={},v=(o,i)=>[...f.slice(4+1024*o+i*4,8+1024*o+i*4)].map(x=>+x.toFixed(4));for(let i=0;i<n;i++){const k=4+i*4;(of[u[k+2]]??=[]).push({x:u[k],y:u[k+1],in:u[k+3],got:v(1,i),want:v(2,i),bgot:v(3,i),bwant:v(4,i)})}
 for(const [k,l] of Object.entries(of)){const xs=l.map(o=>o.x),ys=l.map(o=>o.y);console.log('  picture',k,l.length,'samples, x',Math.min(...xs),'to',Math.max(...xs),'y',Math.min(...ys),'to',Math.max(...ys),'in(1 cloud 2 behind 4 distance 8 front)',[...new Set(l.map(o=>o.in))].join(),JSON.stringify([l[0],l[l.length>>1]]))}
}
