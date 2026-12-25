'use strict';
// Deterministic scenery. Generate only when a theme is chosen, then keep the
// result as an ordinary editable project image. No remote assets or game code.
const scenes=new Map();
function landscape(id){
 if(scenes.has(id))return scenes.get(id);
 const c=document.createElement('canvas');c.width=1600;c.height=900;
 const g=c.getContext('2d'),pi=Math.PI,west=id==='rdr',city=id==='iv';
 let seed=273;
 const rand=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296);
 const rect=(x,y,w,h,col)=>{g.fillStyle=col;g.fillRect(x,y,w,h)};
 const disk=(x,y,r,col)=>{g.fillStyle=col;g.beginPath();g.arc(x,y,r,0,2*pi);g.fill()};
 function grad(x,y,u,v,...colors){
  const a=g.createLinearGradient(x,y,u,v);
  colors.forEach((s,i)=>a.addColorStop(i/(colors.length-1),s));return a
 }
 function path(pts,color,width){
  g.beginPath();pts.forEach(([x,y],i)=>i?g.lineTo(x,y):g.moveTo(x,y));
  if(width){g.strokeStyle=color;g.lineWidth=width;g.stroke()}else{g.fillStyle=color;g.closePath();g.fill()}
 }
 function ridge(y,h,col){
  const pts=[[0,900]];let j=rand()*7;
  for(let x=0;x<=1610;x+=5)pts.push([x,y+h*(.54*Math.sin(j+x*.008)+.24*Math.cos(j+x*.021)+rand()*.13)]);
  path([...pts,[1600,900]],col)
 }
 function blocks(y,max,col,start=0){
  for(let x=start;x<1600;){
   const w=15+Math.floor(rand()*54),h=35+rand()*max*(.58+.4*Math.sin(x*.015));
   rect(x,y-h,w,h+1,col);
   rect(x+5,y-h-6,w*.52,7,col);
   if(rand()<.5)rect(x+w*.5,y-h-24,1,21,col);
   for(let v=y-h+6;v<y;v+=8)for(let u=x+4;u<x+w-4;u+=7)if(rand()<.22)rect(u,v,3,3,city?'#ddd7af80':'#ffc17cab');
   x+=w-1
  }
 }
 if(west){
  rect(0,0,1600,900,grad(0,0,0,900,'#430909','#cf2214','#f25222','#280908'));
  disk(1130,375,291,'#ffca76');
  for(let i=0;i<450;i++)rect(rand()*1600,100+rand()*480,rand()*320,rand()*4,'#ad180c22');
  ridge(525,64,'#ac2416');
  for(const [x,y,w] of [[557,324,185],[859,436,84],[1244,274,139],[1435,371,120]]){
   const pts=[[x-176,700],[x-30,y+135],[x-7,y+115],[x,y+20]];
   for(let i=0;i<=w;i+=4)pts.push([x+i,y+rand()*9+Math.floor(i/36)%2*7]);
   path([...pts,[x+w+8,y+116],[x+w+34,y+133],[x+w+70,y+260],[x+w+270,740]],'#79180e');
   for(let j=0;j<40;j++)rect(x+rand()*w,y+18,rand()*6,rand()*170,'#fd71331f')
  }
  ridge(635,88,'#4e120e');ridge(715,75,'#210e0a');
  function cactus(x,y,s){
   g.save();g.translate(x,y);g.scale(s,s);g.lineCap='round';
   path([[0,0],[4,-124],[2,-238]],'#160e0a',21);
   for(const [dir,h] of [[-1,-138],[1,-93]]){
    g.beginPath();g.moveTo(0,h);g.quadraticCurveTo(dir*45,h,dir*46,h-30);g.lineTo(dir*46,h-85);g.lineWidth=15;g.stroke()
   }g.restore()
  }
  cactus(1440,798,1.65);cactus(728,736,.73);cactus(815,735,.36);
  ridge(780,69,'#130d0b');
  for(let i=0;i<1300;i++){let x=rand()*1600,y=792+Math.sin(x*.009)*25+rand()*120;path([[x,y],[x+rand()*23-10,y-rand()*38],[x+6,y]],'#130d0b')}
  for(let y=0;y<900;y+=2)rect(0,y,555+rand()*45+Math.sin(y*.017)*20,3,'#130e0bef');
  for(let i=0;i<3600;i++)disk(570+rand()**3*147,rand()*900,rand()*3,'#170e0bc9')
 }else if(city){
  rect(0,0,1600,900,grad(0,0,400,900,'#36424a','#b6b7a8','#dddbb9','#54626a'));
  for(let i=0;i<220;i++)rect(rand()*1600,rand()*420,rand()*420,rand()*5,'#f7ebc51a');
  blocks(636,340,'#697172');blocks(652,265,'#354149');
  for(let i=0;i<2;i++){
   let x=794+i*482,y=221+i*80;
   rect(x,y,108,493,'#212b30');rect(x+13,y-54,81,60,'#212b30');
   rect(x+24,y-95,60,48,'#212b30');rect(x+40,y-140,30,58,'#212b30');
   rect(x+53,y-215,4,121,'#212b30');
   for(let j=0;j<7;j++)rect(x+7+j*14,y+9,4,380,'#495359')
  }
  rect(0,652,1600,248,grad(0,652,0,900,'#626e6a','#10181d'));
  for(let i=0;i<3300;i++)rect(rand()*1600,652+rand()*248,rand()*47,1+rand()*2,rand()<.45?'#fff3be22':'#080d1480');
  const ink='#10171c';
  for(let x=0;x<=1600;x+=9){
   const y=225+260*Math.abs(Math.sin((x-1050)/795*pi));
   if(x%27===0)path([[x,y],[x,624-.065*x]],ink,2);
   path([[x,y],[x+10,225+260*Math.abs(Math.sin((x+10-1050)/795*pi))]],ink,7)
  }
  for(let x of [255,1050]){
   for(let i of [0,78]){rect(x+i,201,26,490,ink);rect(x+i-4,197,34,22,ink)}
   for(let y=220;y<560;y+=67){path([[x,y],[x+98,y+67],[x,y+67],[x+98,y]],ink,8)}
   rect(x-15,660,136,39,ink)
  }
  path([[0,624],[1600,520],[1600,545],[0,665]],ink);
  for(let i=0;i<110;i++){let x=rand()*1600;rect(x,625-.065*x,6,3,'#f3cc76')}
  rect(0,0,1600,900,grad(0,0,1150,0,'#070c10','#0c1218eb','#11191e00'))
 }else{
  rect(0,0,1600,900,grad(0,0,0,900,'#194e72','#76a1af','#f3a580','#ffbc76','#27213d'));
  disk(1100,482,137,'#ffebb3');
  for(let i=0;i<135;i++)rect(rand()*1600,260+rand()*260,rand()*280,1+rand()*4,'#f6bd9655');
  ridge(540,62,'#a26c71');ridge(603,54,'#705372');
  blocks(729,200,'#534564');blocks(795,184,'#272841');
  rect(0,795,1600,105,'#171b32');
  function palm(x,y,s,lean){
   g.save();g.translate(x,y);g.scale(s,s);g.rotate(lean);
   const col='#0c1923';
   path([[-20,720],[-5,360],[-8,0],[6,0],[19,360],[24,720]],col);
   for(let i=0;i<17;i++){
    const a=i*2*pi/17,r=123+rand()*120;
    let prev=[0,0];
    for(let k=1;k<=38;k++){
     const t=k/38,u=r*Math.cos(a)*t,v=r*(Math.sin(a)*t*.7+t*t*.85-t*.51),d=(rand()*.42+.58)*Math.sin(t*pi)*42;
     path([prev,[u,v]],col,6-4*t);
     path([prev,[u+d*Math.cos(a)*.5,v+d],[u,v]],col);
     prev=[u,v]
    }
   }
   g.restore()
  }
  palm(1458,290,1.3,-.09);palm(1270,471,.77,-.15);palm(115,361,1.1,.14);palm(316,551,.65,.13);
  rect(0,0,1600,900,grad(0,0,0,900,'#06101eaa','#00000000','#070b17a8'))
 }
 const pixels=g.getImageData(0,0,1600,900),b=pixels.data;
 for(let i=0;i<b.length;i+=4){const n=(rand()-.5)*(west?31:city?24:11);b[i]+=n;b[i+1]+=n;b[i+2]+=n}
 g.putImageData(pixels,0,0);
 const data=c.toDataURL('image/jpeg',.91);scenes.set(id,data);return data
}

function mutedScene(id){
 return {kind:'image',name:'Scenery',x:0,y:0,w:100,h:100,opacity:.22,image:landscape(id),fit:'cover'}
}
function styleScene(v,id,n,single=false){
 // Preset application reflows native buttons. A previously enabled marker
 // cannot survive a layout that replaces its calibrated map tile.
 if(n===41&&v.style){delete v.style.map_overview_player;delete v.style.map_overview_waypoint;delete v.style.map_overview_waypoint_color;delete v.style.map_overview_blips;delete v.style.map_overview_blip_color;delete v.style.map_overview_blip_size;delete v.style.map_overview_sprite_ids;delete v.style.map_overview_centered;delete v.style.map_overview_zoom;delete v.style.map_overview_pan_x;delete v.style.map_overview_pan_y;delete v.style.map_overview_size;delete v.style.map_overview_color}
 const west=id==='rdr',coast=id==='v',hero=n===41||n===34,options=n===33;
 const accent=west?'#ffb440':coast?'#6ae597':'#f4ca71',ink=west?'#ffeac2':'#f6f6f1';
 const bg=west?'#1d100f':coast?'#0c1c28':'#10161b',font=west?'serif':'sans';
 const art=[];
 function box(name,x,y,w,h,color,opacity=1){art.push({kind:'panel',name,x,y,w,h,color,opacity})}
 function caption(text,x,y,w,h,size,color=ink,opts={}){art.push({kind:'text',name:text,text,x,y,w,h,color,opacity:1,size,font,weight:700,...opts})}
 if(hero)v.motion={mode:west?'zoom':coast?'horizontal':'diagonal',period:west?24:20,amount:west?6:8};
 else delete v.motion;
 v.image=hero||options?landscape(id):'';v.background=bg;v.title_color=ink;
 v.style={...v.style,marker:west?'rail':coast?'top':'underline',focus_tint:west?24:coast?20:12,button_pulse:true,reveal_ms:170,selection:accent,hover:'#ffffff',pressed:west?'#fa4826':coast?'#22db90':'#ffad31',fade_ms:240,fade_curve:'out',slider_fill:accent,slider_empty:'#464547',native_tint:ink,panel_color:ink,panel_fill:bg,gradient:west?'#4d1913':coast?'#234153':'#30383c',angle:135,image_fit:'cover'};
 if(n===5)Object.assign(v.style,{gps:true,driving_width:3,route_width:5,map_info:true,route_color:west?"#ffbf55":coast?"#51f3ff":"#ff87b6",map_background:bg,map_legend_fill:bg,map_legend_opacity:92,map_terrain_tint:west?'#ffe4ca':coast?'#d7f7ff':'#faf4e8',map_water_color:west?'#705046':coast?'#296282':'#405869'});
 for(const e of Object.values(v.entries)){
  e.color=ink;e.fill=bg;e.style={...e.style,gradient:'',border:'',native_color:ink}
 }
 if(n===3&&!v.radio_widget){
  // New preset layouts reserve actual space for all twelve stations.
  // Do not overwrite a user's existing custom radio rectangle.
  v.radio_widget=coast?{x:5,y:87,w:90,h:10,enabled:true}:{x:75,y:18,w:22,h:67,enabled:true};
  if(!coast)for(const e of Object.values(v.entries)){e.x=7;e.w=64}
 }
 if(!hero&&!options){
  if(single)art.push(mutedScene(id));
  box('Header wash',0,0,100,13,bg,.46);
  box('Top rule',0,0,100,.33,accent);
  box('Header line',5.5,13,89,.12,ink,.35);
  box('Chapter marker',5.5,12.8,7,.45,accent);
  if(n!==5&&n!==38)caption(String(n).padStart(2,'0'),88,4,6,5,1.45,accent,{align:'right',font:'mono'});
  box('Edge',0,0,.55,100,accent,.6);
  box('Lower rule',0,99.55,100,.45,accent,.8);
  v.layers=art;return
 }
 const pause=n===41;
 const title=pause?'Paused':options?'Options':'San Andreas';
 if(!v.title||v.title===window.EXAMPLE.pages[n].title||v.title===pages[n].title_gxt_key)v.title=title;
 const x=coast?5.4:west?5:6.3;
 Object.assign(v.style,{title_x:x,title_y:coast?5.2:west?9:10,title_size:coast?4.25:west?5.2:5.55,title_font:font,title_weight:900,title_italic:false,baked_title:true,native_title:false,title_image:''});
 if(coast){
  box('Header shade',0,0,100,25,'#041522',.38);
  caption('SAN ANDREAS',62,6,32.5,4,1.14,ink,{align:'right',tracking:.13});
  caption(pause?'STORY MODE':'SINGLE PLAYER',60,10,34.5,4,.93,accent,{align:'right',tracking:.15});
  box('Lower shade',0,85,100,15,'#081725',.68);
  caption('LOS SANTOS',x,87,60,7,2.35,ink,{tracking:.06});
  caption('SAN ANDREAS   /   WEST COAST',x,94,60,3,.87,accent,{tracking:.18});
 }else if(west){
  caption('S A N   A N D R E A S',x,5,30,4,1.01,accent);
  box('Brass rule',x,21,25,.2,accent);
  caption('BONE COUNTY',51,83,44,10,3.3,ink,{align:'right',tracking:.21});
  caption('THE OUTLANDS',60,93,35,4,1.05,accent,{align:'right',tracking:.25});
 }else{
  box('Yellow dash',x,7,3.5,.5,accent);
  caption('SAN ANDREAS',x+4.5,5,38,4,1.12,accent,{tracking:.23});
  box('Lower rule',x,88,87,.17,ink,.68);
  caption('SAN FIERRO',x,89,50,6,1.55,ink,{tracking:.16});
  caption('BAY DISTRICT',62,89,31,6,1.1,accent,{align:'right',tracking:.17});
 }
 const entries=Object.values(v.entries);
 const tabs=coast&&!options;
 let next=x;
 const widths=entries.map(e=>Math.max(10,e.label.length+3)),total=widths.reduce((a,b)=>a+b,0);
 if(options)box('Settings shade',0,0,100,100,'#040810',.52);
 entries.forEach((e,i)=>{
  const k=Object.keys(v.entries)[i];
  if(e.label===pages[n].entries[k]?.gxt_key)e.label=window.EXAMPLE.pages[n].entries[k].label;
  const y=tabs?18:coast?28:26+i*(pause?8:9);
  const left=tabs?next:x,step=89.2*widths[i]/total;
  next+=step;
  const top=coast&&options?y+i*9:y;
  if(west)box('Etched separator '+i,x,top+6.8,25,.12,ink,.36);
  if(!coast&&!west)caption(String(i+1).padStart(2,'0'),x,top,3,6,1,accent,{font:'mono'});
  Object.assign(e,{x:left+(!coast&&!west?3:0),y:top,w:tabs?step-.42:options?40:west?25:33,size:tabs?Math.min(1.4,(step-2.5)/Math.max(1,e.label.length*.56)):options?2:west?2.36:2.24,font,color:ink,opacity:1,fill:'#0a1017'});
  e.size=Math.max(.65,e.size);
  e.style={no_fill:!coast,weight:700,align:tabs?'center':'left',native_color:ink,tracking:tabs?0:.04}
 });
 if(pause){
  const existing=v.pause_map_widget||{enabled:true,player:true,waypoint:true,blips:true,...(window.HUDI_STARTER_MAPS?.waterless?{art:window.HUDI_STARTER_MAPS.waterless}:{})};
  if(!existing.art&&window.HUDI_STARTER_MAPS?.waterless)existing.art=window.HUDI_STARTER_MAPS.waterless;
  v.pause_map_widget={...existing,...(coast?{x:9,y:30,w:82,h:53}:{x:43,y:25,w:50,h:55})};
  v.map_effects=v.map_effects||{viewport:true,zoom:100,pan_x:50,pan_y:50,left:5,right:5,top:5,bottom:5,key_water:true,water_alpha:0,tolerance:12};
 }
 v.layers=art
}
function applyPreset(name,scope){
 if(!presets[name])return;
 remember();
 if(scope==='all'){
  const targets=Array.from({length:44},(_,i)=>i).filter(i=>![33,34,41].includes(i));
  theme.shared_layers=[{...mutedScene(name),pages:targets}]
 }
 for(const [key,v] of Object.entries(theme.pages)){
  if(scope==='page'&&+key!==pid)continue;
  styleScene(v,name,+key,scope==='page')
 }
 artPanel.open=false;sharedMode=false;
 setPage(scope==='all'?41:pid)
}
function showTheme(){
 if(!$('preset').value)$('preset').value='iv';
 const dlg=$('theme-preview');
 if(!dlg.open){$('preview-page').value='41';dlg.showModal()}
 $('preview-page').hidden=$('preset-scope').value==='page';
 const original=theme,old=pid,previous=slot;
 try{
  const single=$('preset-scope').value==='page';
  const page=single?pid:Number($('preview-page').value);
  theme={...original,shared_layers:single?original.shared_layers:[],pages:{[page]:clone(original.pages[page])}};
  pid=page;slot=Number(Object.keys(q().entries)[0]??-1);
  styleScene(q(),$('preset').value,page,single);renderStage();
  const view=$('stage').cloneNode(true);view.id='theme-screen';
  view.querySelectorAll('.art-box').forEach(el=>el.remove());
  $('preview-body').replaceChildren(view);animateScene(view,q().motion);
  view.querySelectorAll('.marker').forEach(m=>m.remove());
  paintMarker(view);
  for(const b of view.querySelectorAll('.entry')){b.style.cursor='pointer';b.onpointerup=()=>b.onpointerenter()}
  $('preview-name').textContent=presets[$('preset').value].name;
  $('confirm-theme').textContent=$('preset-scope').value==='all'?'Apply to all pages':'Apply to page '+page
 }finally{theme=original;pid=old;slot=previous;renderStage()}
}
function filterPages(){
 const needle=$('find-page').value.trim().toLowerCase();
 for(const item of $('pages').children)item.hidden=!item.textContent.toLowerCase().includes(needle)
}
function initThemes(){
 $('apply-preset').onclick=showTheme;
 $('preview-page').onchange=showTheme;
 $('file-actions').addEventListener('click',event=>{if(event.target.tagName==='BUTTON')$('file-actions').hidePopover()});
 $('import').addEventListener('change',()=>$('file-actions').hidePopover());
 $('preview-close').onclick=()=>$('theme-preview').close();
 $('confirm-theme').onclick=()=>{$('theme-preview').close();applyPreset($('preset').value,$('preset-scope').value)};
 for(const [k,p] of Object.entries(presets))$('preview-tabs').append(button(p.name.split(' •')[0],()=>{$('preset').value=k;showTheme()}));
 $('find-page').oninput=filterPages;
 $('redo').onclick=()=>{if(future.length){history.push(theme);theme=future.pop();render()}};
 window.addEventListener('keydown',ev=>{
  if(document.querySelector('dialog[open]')||/INPUT|TEXTAREA|SELECT/.test(ev.target.tagName))return;
  if(ev.ctrlKey&&['z','y'].includes(ev.key.toLowerCase())){
   ev.preventDefault();$(ev.shiftKey||ev.key.toLowerCase()==='y'?'redo':'undo').click()
  }
 })
}

// Match scene.hpp's normalized UV rectangle. The background and opted-in art share one transform.
function animateScene(stage,m){
 const plane=stage.querySelector('.motion-plane');
 if(!plane||!m)return;
 const keys=[];
 for(let i=0;i<=60;i++){
  let t=i/30;if(t>1)t=2-t;t=t*t*(3-2*t);
  const z=m.amount*.01*(m.mode==='zoom'?t:1),s=1/(1-z);
  const x=z*(['horizontal','diagonal'].includes(m.mode)?t:.5);
  const y=z*(m.mode==='vertical'?t:m.mode==='diagonal'?1-t:.5);
  keys.push({transform:'translate('+(-x*s*100)+'%,'+(-y*s*100)+'%) scale('+s+')'})
 }
 plane.animate(keys,{duration:m.period*1000,iterations:Infinity})
}
function scenePlane(stage){
 if(!q().motion)return;
 const plane=document.createElement('div');plane.className='motion-plane';
 Object.assign(plane.style,{position:'absolute',inset:0,pointerEvents:'none',transformOrigin:'0 0',backgroundImage:stage.style.backgroundImage,backgroundSize:stage.style.backgroundSize,backgroundPosition:stage.style.backgroundPosition,backgroundColor:q().background});
 stage.style.backgroundImage='none';stage.prepend(plane);
 const moving=stage.querySelectorAll(':scope > .art[data-motion]');
 if(artPanel.open&&moving.length)return;
 for(const layer of moving)plane.append(layer);
 animateScene(stage,q().motion)
}
function sceneEditor(){
 const panel=$('scene-tools'),dest=$('scene-settings');
 panel.hidden=[5,7,33,38,42,43].includes(pid);dest.replaceChildren();
 if(panel.hidden)return;
 const p=q(),label=document.createElement('label'),sel=document.createElement('select');
 label.textContent='Background motion';
 for(const [id,title] of [['','Still'],['zoom','Slow zoom'],['horizontal','Pan horizontally'],['vertical','Pan vertically'],['diagonal','Diagonal drift']])sel.add(new Option(title,id));
 sel.value=p.motion?.mode||'';
 sel.onchange=()=>{
  remember();
  if(sel.value)p.motion={period:18,amount:8,...p.motion,mode:sel.value};
  else delete p.motion;
  render()
 };
 label.append(sel);dest.append(label);
 if(p.motion){
  makeStyleFields(dest,p.motion,[['period','Loop seconds','number',18,2,120],['amount','Maximum crop %','number',8,1,25]]);
  const tip=document.createElement('small');tip.textContent='Moves the page background image and gradient. Layers marked Move with background join the scene. Buttons stay fixed. Two extra textures are exported.';dest.append(tip)
 }
}
