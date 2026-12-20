// Generates the UI motion textures (first version, to replace by hand drawings if needed). Run: node generate-motion-textures.js
const zlib=require('zlib'),fs=require('fs');
function crc(b){let c,t=crc.t||(crc.t=[...Array(256)].map((_,n)=>{c=n;for(let k=0;k<8;k++)c=c&1?0xedb88320^(c>>>1):c>>>1;return c>>>0}));c=~0;for(const x of b)c=t[(c^x)&255]^(c>>>8);return ~c>>>0}
function png(name,w,h,f){const raw=Buffer.alloc((w+1)*h);for(let y=0;y<h;y++)for(let x=0;x<w;x++)raw[y*(w+1)+1+x]=Math.max(0,Math.min(255,Math.round(255*f(x+.5,y+.5))));
 const ch=(t,d)=>{const b=Buffer.concat([Buffer.from(t),d]),l=Buffer.alloc(4),c=Buffer.alloc(4);l.writeUInt32BE(d.length);c.writeUInt32BE(crc(b));return Buffer.concat([l,b,c])};
 const H=Buffer.alloc(13);H.writeUInt32BE(w,0);H.writeUInt32BE(h,4);H[8]=8;H[9]=0;
 fs.writeFileSync(__dirname+'/'+name+'.png',Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),ch('IHDR',H),ch('IDAT',zlib.deflateSync(raw)),ch('IEND',Buffer.alloc(0))]));console.log(name)}
let sd=7;const R=()=>{sd=(sd*1664525+1013904223)>>>0;return sd/2**32};
const hash=(x,y,s)=>{let n=(x*374761393+y*668265263+s*1274126177)|0;n=Math.imul(n^(n>>>13),1274126177);return((n^(n>>>16))>>>0)/2**32};
const sm=t=>t*t*(3-2*t),cl=x=>Math.max(0,Math.min(1,x)),mix=(a,b,t)=>a+(b-a)*t,ss=(a,b,x)=>sm(cl((x-a)/(b-a)));
function noise(u,v,n,s){const x=u*n,y=v*n,i=Math.floor(x),j=Math.floor(y),a=sm(x-i),b=sm(y-j),m=k=>((k%n)+n)%n,g=(p,q)=>hash(m(p),m(q),s);return mix(mix(g(i,j),g(i+1,j),a),mix(g(i,j+1),g(i+1,j+1),a),b)}
const fbm=(u,v,n,o,s)=>{let r=0,a=.5,t=0;for(let k=0;k<o;k++){r+=a*noise(u,v,n<<k,s+k);t+=a;a*=.5}return r/t};
// distance fields: 0.5 = edge, above = inside, 32 px (in a 256 cell) from edge to full range
const enc=(d,r)=>cl(.5-d/(2*r));
png('T_UI_Noise_Tile',256,256,(x,y)=>cl((fbm(x/256,y/256,8,4,3)-.5)*1.9+.5));
png('T_UI_Stamp_Out',1024,1024,(x,y)=>{const u=x/1024,v=y/1024;const wear=fbm(u,v,5,4,21),gr=fbm(u,v,96,2,40),sp=fbm(u,v,40,2,60);
 const thr=mix(.12,.40,ss(.50,.74,wear));return (.90+.10*ss(.35,.65,fbm(u,v,12,3,80)))*ss(thr-.05,thr+.05,gr)*ss(.14,.21,sp)});
// confetti: 4 shapes x 4 angles
png('T_UI_Confetti_Atlas',512,512,(x,y)=>{const c=Math.floor(x/128),r=Math.floor(y/128);let px=x-c*128-64,py=y-r*128-64;const a=[0,.35,.8,1.25][r];
 let qx=px*Math.cos(a)+py*Math.sin(a),qy=-px*Math.sin(a)+py*Math.cos(a),d;const box=(X,Y,w,h,k)=>{const i=Math.abs(X)-w+k,j=Math.abs(Y)-h+k;return Math.hypot(Math.max(i,0),Math.max(j,0))+Math.min(Math.max(i,j),0)-k};
 if(c==0)d=box(qx,qy,23,37,4);else if(c==1)d=box(qx-9*Math.sin(qy/13),qy,15,37,6)*.85;else if(c==2)d=Math.hypot(qx,qy*(1+.18*r))/(1)-36;else d=box(qx,qy,31,31,4);return enc(d,16)});
// wind: wavy strokes with round ends, tile in X
const W=[];[[34,7,390],[70,4,180],[104,5.5,300],[150,7,220],[190,4,390],[224,5.5,180]].forEach(([y,w,l],i)=>{for(let k=0;k<2;k++)W.push({y:y+(k?9:0),w:k?w*.6:w,l:k?l*.5:l,x:(i*317+k*560)%1024,p:i*1.7})});
png('T_UI_WindLines',1024,256,(x,y)=>{let m=0;for(const s of W){const yc=s.y+7*Math.sin(2*Math.PI*x/512+s.p);let dx=((x-s.x)%1024+1024)%1024;if(dx>512+s.l/2)dx-=1024;const ex=Math.max(0,-dx,dx-s.l);m=Math.max(m,cl(.5-(Math.hypot(ex,y-yc)-s.w/2*(1-.35*cl(dx/s.l)))))}return m});
const smin=(a,b,k)=>{const h=Math.max(k-Math.abs(a-b),0)/k;return Math.min(a,b)-h*h*k/4};
function puffs(list,X,Y,t){let d=1e3,hole=1e3;for(const p of list){const T=cl((t-p.t0)/p.life);if(T<=0||T>=1)continue;const e=1-(1-T)**3,x=p.x+p.vx*e,y=p.y+p.vy*e-p.up*T,r=p.r*Math.min(1,T*6+.25)*(T<.5?1:1-ss(.5,1,T));if(r<.6)continue;d=smin(d,Math.hypot(X-x,Y-y)-r,9)}return d}
// dust: ring of puffs pushed outwards on the floor
const D=[];for(let i=0;i<16;i++){const a=i/16*2*Math.PI+.2*R();D.push({x:128+18*Math.cos(a),y:150+6*Math.sin(a),vx:(66+12*R())*Math.cos(a),vy:(30+6*R())*Math.sin(a),up:10+16*R(),r:17+9*R(),t0:.06*R(),life:.86+.13*R()})}
for(let i=0;i<5;i++)D.push({x:128,y:148,vx:(R()-.5)*70,vy:-10*R(),up:34+20*R(),r:15+7*R(),t0:.02+.06*R(),life:.7+.25*R()});
png('T_UI_Dust_Flipbook',2048,2048,(x,y)=>{const c=Math.floor(x/256),r=Math.floor(y/256),f=r*8+c;return enc(puffs(D,x-c*256,y-r*256,(f+.6)/64),24)});
const S=[];for(let i=0;i<7;i++){const a=i/7*2*Math.PI;S.push({x:128+10*Math.cos(a),y:150+8*Math.sin(a),vx:46*Math.cos(a)+(R()-.5)*14,vy:26*Math.sin(a),up:38+22*R(),r:22+12*R(),t0:.06*R(),life:.9+.1*R()})}
png('T_UI_Smoke_Puff_Flipbook',1024,1024,(x,y)=>{const c=Math.floor(x/256),r=Math.floor(y/256),f=r*4+c;return enc(puffs(S,x-c*256,y-r*256,(f+.6)/16),24)});
