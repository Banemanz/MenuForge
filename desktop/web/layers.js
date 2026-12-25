'use strict';
let sharedMode=false,artIndex=0,artClip=null;
const artKinds=['panel','ellipse','wedge','text','image'];
const artFonts=['sans','serif','mono','custom','custom2','custom3','custom4'];
const artPanel=document.getElementById('art-panel');
function validLayers(p,asset){
 const a=p.layers??[];
 return Array.isArray(a)&&a.length<=64&&a.every(l=>l&&artKinds.includes(l.kind)&&
 ['x','y','w','h','opacity'].every(k=>Number.isFinite(l[k]))&&
 (!l.image||asset(l.image,'image/(png|jpeg|webp|gif)'))&&(!l.font||artFonts.includes(l.font))&&
 [l.name,l.text].every(t=>t==null||typeof t==='string'&&t.length<=512)&&
 [l.color,l.stroke,l.end].every(c=>!c||/^#[a-f0-9]{6}$/i.test(c)));
}
function paintMarker(stage){
 const s=q().style||{},m=s.marker||'',base=s.selection||'#ffcc66';
 function show(el,c,pressed=false){
  stage.querySelectorAll('.marker').forEach(x=>x.remove());
  for(const art of stage.querySelectorAll('.art[data-trigger]')){
   const t=Number(art.dataset.trigger),active=!!el&&Math.abs(t)===Number(el.dataset.slot)+1&&(t>0||pressed);
   if(art.hidden===active){
    art.hidden=!active;art.style.display=active?'flex':'none';
    if(active)art.playMotion();else art.getAnimations().forEach(a=>a.cancel());
   }
  }
  if(!el)return;
  const duration=s.reveal_ms||0;
  function mark(cls){
   const t=document.createElement('i');t.className='marker '+cls;t.style.color=c;el.append(t);
   if(s.button_pulse){
    if(pressed)t.style.scale='.9';
    else t.animate([{scale:'.96'},{scale:'1'}],{duration:600,iterations:Infinity,direction:'alternate',easing:'ease-in-out'});
   }
   return t
  }
  function sweep(t,axis){
   if(duration){t.style.transformOrigin='top left';t.animate([{transform:'scale'+axis+'(0)'},{transform:'scale'+axis+'(1)'}],{duration,easing:'cubic-bezier(.33,1,.68,1)'})}
  }
  if(s.focus_tint){
   const t=mark('tint');t.style.background=c;t.style.opacity=s.focus_tint/100;sweep(t,'X')
  }
  if(m==='none')return;
  const t=mark(m);
  if(m==='underline'||m==='top'||m==='rail'){
   t.style.background=c;
   if(m==='rail')t.style.width=el.offsetHeight*.11+'px';
   else {t.style.height='11%';if(m==='underline')t.style.top='auto'}
   sweep(t,m==='rail'?'Y':'X')
  }else if(!m)t.style.border='1px solid '+c;
 }
 const selected=stage.querySelector('.entry.selected');show(selected,base);
 stage.querySelectorAll('.entry').forEach(el=>{
  el.onpointerenter=()=>show(el,s.hover||base);
  el.onpointerleave=()=>show(selected,base);
  el.addEventListener('pointerdown',ev=>{if(!ev.button)show(el,s.pressed||s.hover||base,true)});
  el.addEventListener('pointerup',()=>show(el,s.hover||base))
 })
}
function artGeometry(el,l){
 Object.assign(el.style,{left:l.x+'%',top:l.y+'%',width:l.w+'%',height:l.h+'%',transform:'rotate('+(l.rotate||0)+'deg)'})
}
const bindingNames=['Constant 100%','Selected slot','Pointer held','Waypoint set','Widescreen','Page time · 10 s','Time of day','Night · 20–06','Minute of hour','Player loaded','Page number','Player health','Player armour'];
const bindingPreview=new Map();
const nativeClicks=new Set([2,5,7,8,9,30,31,58,54,24,25,26,33,34,35,43,46,47,48,49,50,51,52,59,60,63,64,65]);
const captionKeys=['value','health','armour','clock','page','slot','seconds','waypoint'];
function captionPreview(s,a){
 const val=n=>bindingPreview.get(n)??75,m=Math.round(val(6)*1439/100),pad=n=>String(n).padStart(2,'0');
 const fields={value:previewValue(a),health:val(11),armour:val(12),clock:pad(Math.floor(m/60))+':'+pad(m%60),page:pad(pid),slot,seconds:Math.round(val(5)/10),waypoint:+(val(3)>0)};
 const runs=[];let flags=0;
 function emit(t){
  if(!runs.length||runs.at(-1).flags!==flags)runs.push({flags,text:''});
  runs.at(-1).text+=t;return t;
 }
 let count=0,invalid=false;
 const out=s.replace(/\{\{|\{[a-z]+\}|./gsu,t=>{
  count++;if(t==='{{')return emit('{');
  if(t==='{accent}'){flags|=1;return ''}
  if(t==='{bold}'){flags|=2;return ''}
  if(t==='{italic}'){flags|=4;return ''}
  if(t==='{dim}'){flags|=8;return ''}
  if(t==='{reset}'){flags=0;return ''}
  if(t.startsWith('{')){const key=t.slice(1,-1);if(!captionKeys.includes(key)){invalid=true;return t}return emit(String(fields[key]))}
  return emit(t);
 });
 return {out,runs,error:invalid?'Unknown token. Use {{ for a literal brace.':s.split('\n').length>4?'Use up to four lines.':count>64?'Limit is 64 characters including tokens.':''};
}
function showCaption(target,runs,a){
 const block=document.createElement('span');
 for(const run of runs){
  const part=document.createElement('span');part.textContent=run.text;
  if(run.flags&1)part.style.color=a.caption_accent||'#83e5bc';
  if(run.flags&2)part.style.textShadow='.045em 0 currentColor';
  if(run.flags&4)part.style.fontStyle='italic';
  if(run.flags&8)part.style.filter='brightness(60%)';
  block.append(part);
 }
 target.replaceChildren(block);
}
function templateField(parent,a){
 const group=document.createElement('div'),label=document.createElement('label'),input=document.createElement('textarea'),add=document.createElement('select'),example=document.createElement('output');
 group.className='caption-editor';example.setAttribute('aria-live','polite');
 label.textContent='Text template';input.rows=3;input.placeholder='HP {health}%   {clock}';input.value=a.template||'';label.append(input);
 add.setAttribute('aria-label','Insert live value');add.add(new Option('Insert live value…',''));
 for(const key of captionKeys)add.add(new Option('{'+key+'}',key));
 let changed=false;
 function update(commit){
  const {out,error,runs}=captionPreview(input.value,a);
  input.setCustomValidity(error);example.classList.toggle('error',!!error);if(error||!out)example.textContent=error||'Templates replace numeric readouts.';
  else showCaption(example,runs,a);
  if(commit&&!error){
   if(!changed)remember();changed=true;
   if(input.value)a.template=input.value;else delete a.template;
  }
 }
 input.oninput=()=>update(true);input.onblur=()=>{changed=false;if(!input.validity.valid){input.value=a.template||'';update(false)}};
 add.onchange=()=>{if(add.value){input.setRangeText('{'+add.value+'}',input.selectionStart,input.selectionEnd,'end');add.value='';update(true);input.focus()}};
 const toolbar=document.createElement('div');toolbar.className='caption-toolbar';
 for(const key of ['accent','bold','italic','dim','reset']){
  const control=button(key[0].toUpperCase()+key.slice(1),()=>{
   const start=input.selectionStart,end=input.selectionEnd;
   const selected=input.value.slice(start,end),prefix='{'+key+'}';
   input.setRangeText(prefix+selected+(selected&&key!=='reset'?'{reset}':''),start,end,'end');
   update(true);input.focus();
  });
  control.onmousedown=e=>e.preventDefault();toolbar.append(control);
 }
 group.append(label,toolbar,add);
 const appearance=document.createElement('div');appearance.className='caption-style';
 makeStyleFields(appearance,a,[['caption_color','Text tint','color','#ffffff'],['caption_accent','Accent tint','color','#83e5bc'],['caption_align','Text alignment','select','center',['left','center','right'],['Left','Center','Right']]]);
 example.style.textAlign=a.caption_align||'center';
 if(a.caption_color)example.style.color=a.caption_color;
 group.append(appearance,example);parent.append(group);update(false);return ()=>update(false);
}
function previewValue(a){return a.source||a.effect===9?(bindingPreview.get(a.source)??75):100}
function hierarchyOK(layers){
 const seen=new Set();
 for(const l of layers){
  const a=l.animation;if(!a)continue;
  if(a.parent&&!seen.has(a.parent))return false;
  if(a.node){if(seen.has(a.node))return false;seen.add(a.node)}
 }
 return true;
}
function paintLayers(stage){
 stage.classList.toggle('art-mode',artPanel.open);
 const shared=theme.shared_layers||[];
 [...shared,...(q().layers||[])].forEach((l,index)=>{
  const global=index<shared.length,i=global?index:index-shared.length;
  if(global&&l.pages?.length&&!l.pages.includes(pid))return;
  if(l.hidden)return;
  const el=document.createElement('div');el.dataset.layer=i;el.dataset.scope=global?'shared':'page';el.className='art';artGeometry(el,l);
  Object.assign(el.style,{position:'absolute',display:'flex',alignItems:'center',whiteSpace:'pre-wrap',overflowWrap:'anywhere',overflow:'hidden',zIndex:l.animation?3:l.front?2:0,opacity:l.opacity,pointerEvents:'none',borderRadius:l.kind==='ellipse'?'50%':(l.radius||0)+'cqw'});
  if(l.stroke)el.style.border=(l.thickness||0)+'cqw solid '+l.stroke;
  if(l.kind==='wedge')el.style.clipPath='polygon(0 0,100% 0,80% 100%,0 100%)';
  if(l.kind==='text'){
   const t=document.createElement('span');t.style.width='100%';t.textContent=l.text||'';el.append(t);
   Object.assign(el.style,{fontFamily:fonts[l.font||'sans'],fontSize:(l.size||2)+'cqw',fontWeight:l.weight||400,color:l.color||'#ffffff',letterSpacing:(l.tracking||0)+'cqw',lineHeight:1.1,textAlign:l.align||'left'})
  }else if(l.kind==='image'){
   if(l.image){const im=new Image();im.src=l.image;Object.assign(im.style,{height:'100%',width:'100%',objectFit:l.fit||'cover'});el.append(im)}
  }else if(l.color)el.style.background=l.end?grad(l.color,l.end,l.angle||0):l.color;
  if(l.move_with_scene&&!l.front)el.dataset.motion="";
  stage.append(el);
  if(l.animation&&!artPanel.open){
   const a=l.animation,frames=[];
   const value=previewValue(a);
   if((a.effect===1&&value<(a.level||0))||(a.effect===2&&value>=(a.level||0))||(a.effect>=4&&a.effect<=7&&!value)){el.remove();return}
   if(a.focus_order&&a.click_slot===Number(slot)+1)el.style.boxShadow='inset 0 -3px '+(a.caption_accent||'#83e5bc');
   if(a.template||a.effect===8||a.effect===9){
    const mins=Math.round(value*1439/100),digits=n=>String(n).padStart(2,'0');
    const text=document.createElement('span');text.className='bound-number';
    text.style.whiteSpace='pre';text.textContent=a.template?captionPreview(a.template,a).out:a.effect===8?value+'%':digits(Math.floor(mins/60))+':'+digits(mins%60);
    const lines=text.textContent.split('\n'),cols=Math.max(1,...lines.map(x=>Array.from(x).length));
    Object.assign(text.style,{position:'absolute',inset:'0 3%',display:'flex',alignItems:'center',justifyContent:a.caption_align||'center',textAlign:a.caption_align||'center',color:a.caption_color||'white',font:'bold '+Math.min(l.h*.43/lines.length,l.w/cols)+'cqw/1.2 monospace'});
    if(a.template)showCaption(text,captionPreview(a.template,a).runs,a);
    el.append(text);
   }
   if(a.effect>=4&&a.effect<=7){
    const inset=[0,0,0,0];inset[[1,0,3,2][a.effect-4]]=100-value;
    el.style.clipPath='inset('+inset.map(n=>n+'%').join(' ')+')';
   }
   if(a.effect===3)el.style.filter='opacity('+value+'%)';
   let outer=el,parent=a.parent;
   for(let depth=0;parent&&depth<16;depth++){
    const owner=q().layers.slice(0,i).find(x=>x.animation?.node===parent);
    const motion=owner?.animation;
    if(!motion||owner.hidden){outer.remove();return}
    const n=previewValue(motion);
    if((motion.effect===1&&n<(motion.level||0))||(motion.effect===2&&n>=(motion.level||0))||((motion.effect===3||motion.effect>=4&&motion.effect<=7)&&!n)){outer.remove();return}
    const group=document.createElement('div');
    group.className='art motion-group';
    Object.assign(group.style,{position:'absolute',inset:'0',pointerEvents:'none',zIndex:3,transformOrigin:(owner.x+owner.w/2)+'% '+(owner.y+owner.h/2)+'%'});
    if(motion.effect===3)group.style.filter='opacity('+n+'%)';
    outer.replaceWith(group);group.append(outer);outer=group;
    const path=motion.keys||Array.from({length:61},(_,j)=>{
     let t=1-Math.abs(1-j/30);t=t*t*(3-2*t);
     return {at:j*100/60,dx:t*motion.dx,dy:t*motion.dy,scale:100+t*(motion.scale-100),opacity:100+t*(motion.opacity-100)}
    });
    group.playMotion=()=>group.animate(path.map(k=>({offset:k.at/100,transform:'translate('+k.dx+'%,'+k.dy+'%) scale('+k.scale/100+')',opacity:k.opacity/100})),{duration:motion.period_ms,iterations:motion.once?1:Infinity,fill:'forwards'});
    if(motion.trigger){group.dataset.trigger=motion.trigger;group.hidden=true;group.style.display='none'}else group.playMotion();
    parent=motion.parent;
   }
   if(a.keys?.length)for(const k of a.keys){
    frames.push({offset:k.at/100,transform:'translate('+(100*k.dx/l.w)+'%,'+(100*k.dy/l.h)+'%) rotate('+(l.rotate||0)+'deg) scale('+(k.scale/100)+')',opacity:l.opacity*k.opacity/100});
   }else for(let j=0;j<=60;j++){
    let t=1-Math.abs(1-j/30);t=t*t*(3-2*t);
    frames.push({transform:'translate('+(100*a.dx*t/l.w)+'%,'+(100*a.dy*t/l.h)+'%) rotate('+(l.rotate||0)+'deg) scale('+(1+t*(a.scale/100-1))+')',opacity:l.opacity*(1+t*(a.opacity/100-1))});
   }
   el.playMotion=()=>el.animate(frames,{duration:a.period_ms,iterations:a.once?1:Infinity,fill:"forwards"});
   if(a.trigger){el.dataset.trigger=a.trigger;el.hidden=true;el.style.display='none'}else el.playMotion();
  }
  if(global!==sharedMode||!artPanel.open||i!==artIndex||l.locked)return;
  const box=document.createElement('div'),grip=document.createElement('i');box.className='art-box';artGeometry(box,l);box.append(grip);stage.append(box);
  box.onpointerdown=ev=>{
   if(ev.button!==0)return;
   let moved=false;
   ev.preventDefault();box.setPointerCapture(ev.pointerId);
   const children=[],nodes=new Set();
   if(!global&&l.animation?.node){
    nodes.add(l.animation.node);
    q().layers.forEach((child,j)=>{
     if(!nodes.has(child.animation?.parent))return;
     if(child.animation.node)nodes.add(child.animation.node);
     children.push([child,clone(child),stage.querySelector('.art[data-scope="page"][data-layer="'+j+'"]')]);
    });
   }
   const start=clone(l),s=stage.getBoundingClientRect(),angle=(l.rotate||0)*Math.PI/180;
   const cap=(n,min,max)=>Math.max(min,Math.min(max,Math.round(n*100)/100));
   box.onpointermove=e=>{
    const dx=e.clientX-ev.clientX,dy=e.clientY-ev.clientY;
    if(!moved&&Math.abs(dx)+Math.abs(dy)<2)return;
    if(!moved){remember();moved=true}
    if(ev.target===grip){
     const c=Math.cos(angle),sn=Math.sin(angle);
     l.w=cap(start.w+(dx*c+dy*sn)*100/s.width,.05,250);
     l.h=cap(start.h+(dy*c-dx*sn)*100/s.height,.05,250);
     const dw=(l.w-start.w)*s.width,dh=(l.h-start.h)*s.height;
     l.x=cap(start.x+((c-1)*dw-sn*dh)/2/s.width,-150,150);
     l.y=cap(start.y+(sn*dw+(c-1)*dh)/2/s.height,-150,150);
    }else{
     l.x=cap(start.x+dx*100/s.width,-150,150);l.y=cap(start.y+dy*100/s.height,-150,150)
    }
    for(const [child,orig,element] of children){
     child.x=cap(l.x+(orig.x-start.x)*l.w/start.w,-150,150);
     child.y=cap(l.y+(orig.y-start.y)*l.h/start.h,-150,150);
     child.w=cap(orig.w*l.w/start.w,.05,250);child.h=cap(orig.h*l.h/start.h,.05,250);
     if(element)artGeometry(element,child);
    }
    artGeometry(el,l);artGeometry(box,l)
   };
   box.onpointerup=box.onpointercancel=()=>{box.onpointermove=null;render()}
  }
 })
}
function independentPage(){return ![5,7,33,38,42,43].includes(pid)}
function layerTools(){
 const d=$('art-tools'),a=(sharedMode?theme.shared_layers:q().layers)||[];d.replaceChildren();
 function scope(shared){sharedMode=shared;artIndex=0;render()}
 d.append(button('Page layers',()=>scope(false),!sharedMode),button('Shared layers',()=>scope(true),sharedMode),document.createElement('br'));
 $('edit-art').textContent=artPanel.open?'Finish layers':'Edit layers';
 artIndex=Math.max(0,Math.min(artIndex,a.length-1));
 function insert(l){
  if(l.animation){delete l.animation.node;delete l.animation.parent}
  if(l.animation&&(sharedMode||!independentPage()||a.filter(x=>x.animation).length>=16))return alert('Animated artwork needs a supported page with fewer than 16 animated layers.');
  if(l.animation?.click_slot&&!NATIVE[pid].entries.some(e=>e.slot===l.animation.click_slot-1&&nativeClicks.has(e.action_id)))return alert('Clear the click action before copying to this page.');
  if(l.animation?.trigger&&!q().entries[Math.abs(l.animation.trigger)-1])return alert('The destination page lacks this native button. Set Play while to Always before copying.');
  if(a.length>=64)return alert('64 layers per page');
  if(l.font?.startsWith('custom')&&(sharedMode||!fontSource(q(),l.font)))return alert('Import the matching font slot first.');
  remember();if(sharedMode)theme.shared_layers=a;else{delete l.pages;q().layers=a}artIndex=a.push(l)-1;render()
 }
 for(const kind of artKinds)d.append(button('+ '+kind,()=>insert({kind,name:kind+' '+(a.length+1),x:15,y:25,w:35,h:18,opacity:1,color:kind==='text'?'#ffffff':'#435770',...(kind==='text'?{text:'New heading',size:3,weight:700}:{})})));
 if(!sharedMode&&independentPage())d.append(button('+ Live label',()=>insert({
  kind:'panel',name:'Live label',front:true,x:64,y:8,w:29,h:6,opacity:1,color:'#132631',
  animation:{period_ms:1000,dx:0,dy:0,scale:100,opacity:100,source:11,template:'HP {health}%   {clock}'}
 })));
 if(!sharedMode&&independentPage())d.append(button('+ Vital signs',()=>{
  if(a.length>61||a.filter(x=>x.animation).length>13)return alert('Free three animated layer slots first.');
  let node=1;while(a.some(x=>x.animation?.node===node))node++;
  const motion={period_ms:1400,dx:0,dy:0,scale:100,opacity:100};
  const shape={kind:'panel',x:71,y:9,w:23,h:7,opacity:1,front:true};
  remember();q().layers=a;artIndex=a.length;
  a.push({...shape,name:'Vitals',color:'#10222d',animation:{...motion,node}},
   {...shape,name:'Health',x:72,y:10.5,w:21,h:1.5,color:'#71e3b2',animation:{...motion,parent:node,source:11,effect:4}},
   {...shape,name:'Armour',x:72,y:13,w:21,h:1.5,color:'#8abaff',animation:{...motion,parent:node,source:12,effect:4}});
  render();
 }));
 if(artClip)d.append(button('Paste layer',()=>insert(clone(artClip))));
 if(!a.length)return;
 const list=document.createElement('select');list.size=Math.min(a.length+1,6);list.style.width='100%';list.id='layer-list';
 a.forEach((l,i)=>list.add(new Option((i+1)+' · '+(l.name||l.kind)+(l.hidden?' [off]':'')+(l.locked?' [locked]':''),i)));
 list.value=artIndex;list.onchange=()=>{artIndex=+list.value;render()};d.append(list);
 const l=a[artIndex];
 if(sharedMode){
  const label=document.createElement('label'),ids=document.createElement('input');
  label.textContent='Page IDs (empty for all)';
  ids.value=(l.pages||[]).join(', ');
  ids.onchange=()=>{
   const values=ids.value.trim()?ids.value.trim().split(/[, ]+/):[];
   if(values.some(s=>!/^\d{1,2}$/.test(s)||+s>43)){alert('Enter page numbers 0–43 separated by commas.');render();return}
   remember();l.pages=[...new Set(values.map(Number))];render()
  };
  label.append(ids);d.append(label)
 }
 function move(delta){
  const j=artIndex+delta;if(j<0||j>=a.length)return;
  const trial=a.slice();trial.splice(artIndex,1);trial.splice(j,0,l);
  if(!hierarchyOK(trial))return alert('Keep parents before children or detach the child first.');
  remember();a.splice(artIndex,1);a.splice(j,0,l);artIndex=j;render()
 }
 function detach(){if(l.animation?.node)for(const child of a)if(child.animation?.parent===l.animation.node)delete child.animation.parent}
 d.append(button('Back',()=>move(-1)),button('Forward',()=>move(1)),button('Duplicate',()=>insert(clone(l))),button('Copy layer',()=>{artClip=clone(l);layerTools()}),button('Delete',()=>{remember();detach();a.splice(artIndex,1);render()}));
 makeStyleFields(d,l,[['name','Layer name','text',''],['hidden','Hide','checkbox',false],['locked','Lock canvas position','checkbox',false]]);
 if(!sharedMode&&independentPage()){
  if(l.animation){
   const hierarchy=document.createElement('fieldset'),legend=document.createElement('legend'),parent=document.createElement('select');
   legend.textContent='Live widget';hierarchy.append(legend);parent.setAttribute('aria-label','Parent widget');
   parent.add(new Option('No parent',-1));
   a.slice(0,artIndex).forEach((x,i)=>{
    if(x.animation)parent.add(new Option((i+1)+' · '+x.name,i,false,!!l.animation.parent&&x.animation.node===l.animation.parent));
   });
   parent.onchange=()=>{
    remember();const target=a[Number(parent.value)]?.animation;
    if(!target)delete l.animation.parent;
    else{
     if(!target.node){let id=1;while(a.some(x=>x.animation?.node===id))id++;target.node=id}
     l.animation.parent=target.node;
    }
    render();
   };
   hierarchy.append(parent);
   makeStyleFields(hierarchy,l.animation,[['source','Bind to','select',0,bindingNames.map((_,i)=>i),bindingNames],['effect','Response','select',0,[0,1,2,3,4,5,6,7,8,9],['None','Play at or above','Play below','Opacity','Fill from left','Fill from bottom','Fill from right','Fill from top','Text · percentage','Text · game clock']],['level','Threshold %','number',0,0,100],['once','Play once per activation','checkbox',false]]);
   const refreshCaption=templateField(hierarchy,l.animation);
   if(l.animation.source||l.animation.effect===9){
    const lab=document.createElement('label'),slider=document.createElement('input');
    slider.type='range';slider.min=0;slider.max=100;slider.value=previewValue(l.animation);
    lab.textContent='Simulated value '+slider.value+'%';
    slider.oninput=()=>{bindingPreview.set(l.animation.source,+slider.value);refreshCaption();lab.firstChild.textContent='Simulated value '+slider.value+'%'};
    lab.append(slider);hierarchy.append(lab);
   }
   hierarchy.append(button('Preview widgets',()=>{artPanel.open=false}));d.append(hierarchy);
   const targets=[0],labels=['No action'];
   for(const entry of NATIVE[pid].entries){
    if(entry.slot<12&&nativeClicks.has(entry.action_id)&&q().entries[entry.slot]){
     targets.push(entry.slot+1);labels.push(entry.slot+' · '+(q().entries[entry.slot].label||entry.gxt_key));
    }
   }
   if(targets.length>1)makeStyleFields(d,l.animation,[['click_slot','Click action','select',0,targets,labels]]);
   if(l.animation.click_slot){
    makeStyleFields(d,l.animation,[['focus_order','Focus order · keyboard / controller','select',0,Array.from({length:14},(_,i)=>i),['Native',...Array.from({length:12},(_,i)=>String(i+1)),'Spatial']]]);
    const hint=document.createElement('small');hint.textContent='Choose Spatial on each button to move by position. Left / Right keeps native value controls. Up / Down follows numbered order at the edge.';d.append(hint);
   }
   if(l.animation.effect===9)hierarchy.append('Clock uses game time. The preview slider simulates a day.');
   const triggers=[0],names=['Always'];
   for(const [id,v] of Object.entries(q().entries)){
    triggers.push(+id+1,-id-1);names.push('Focus · '+id+' '+v.label,'Mouse held · '+id+' '+v.label);
   }
   makeStyleFields(d,l.animation,[['trigger','Play while','select',0,triggers,names]]);
   makeStyleFields(d,l.animation,[[ 'period_ms','Loop duration (ms)','number',2500,250,120000],['dx','Travel X % of page','number',0,-100,100],['dy','Travel Y % of page','number',0,-100,100],['scale','End scale %','number',100,10,300],['opacity','End opacity % of start','number',100,0,100]].slice(0,l.animation.keys?1:5));
   d.append(button('Edit keyframes',()=>editMotionKeys(l.animation)));
   if(l.animation.keys)d.append(button('Return to simple motion',()=>{remember();delete l.animation.keys;render()}));
   d.append(button('Remove animation',()=>{remember();detach();delete l.animation;render()}));
   const note=document.createElement('small');note.textContent='Close Visual layers to play. Animated artwork sits above baked buttons and returns to its starting position.';d.append(note);
  }else d.append(button('Animate independently',()=>{
   if(a.filter(x=>x.animation).length>=16)return alert('Maximum 16 animated layers per page.');
   remember();delete l.move_with_scene;l.front=true;l.animation={period_ms:2500,dx:0,dy:-2,scale:100,opacity:100};render();
  }));
 }
 if(!l.move_with_scene&&!l.animation)makeStyleFields(d,l,[['front','Above baked buttons','checkbox',false]]);
 if(!l.front){
  makeStyleFields(d,l,[['move_with_scene','Move with background','checkbox',false]]);
  if(l.move_with_scene){
   const note=document.createElement('small');
   note.textContent='Enable Background motion on the page. Close the layer panel to preview. Moving layers sit behind fixed artwork.';
   d.append(note);
  }
 }
 const number=(k,n,min,max,v=0)=>[k,n,'number',v,min,max];
 if(!l.locked)makeStyleFields(d,l,[number('x','X %',-150,150),number('y','Y %',-150,150),number('w','Width %',.05,250),number('h','Height %',.05,250),number('rotate','Rotation',-360,360)]);
 const color=(k,n)=>[k,n,'color','#ffffff'];
 makeStyleFields(d,l,[number('opacity','Opacity',0,1,1),number('radius','Radius',0,50),color('stroke','Border'),number('thickness','Border width',0,5)]);
 if(l.kind==='image'){imagePicker(d,l,'image','Layer artwork');makeStyleFields(d,l,[['fit','Image fit','select','cover',['cover','contain','fill']]])}
 else if(l.kind==='text')makeStyleFields(d,l,[['text','Caption','text',''],color('color','Text color'),['font','Typeface','select','sans',sharedMode?artFonts.slice(0,3):artFonts],number('size','Type size',.1,40,2),['weight','Weight','select',400,[100,200,300,400,500,600,700,800,900]],number('tracking','Letter spacing',-1,3),['align','Alignment','select','left',['left','center','right']]]);
 else makeStyleFields(d,l,[color('color','Fill'),color('end','Gradient end'),number('angle','Gradient angle',0,360)]);
 for(const input of d.querySelectorAll('input[type=number]'))input.step='0.01';
}
artPanel.ontoggle=()=>{render();if(artPanel.open)artPanel.parentElement.scrollTop=0};
document.getElementById('edit-art').onclick=()=>{artPanel.open=!artPanel.open};

// Pause compositions use ordinary editable layers and the original seven slots.
function pauseDesign(id){
 const v=theme.pages['41'],a=[];
 function shape(name,x,y,w,h,color,extra={}){a.push({name,kind:'panel',x,y,w,h,opacity:1,color,...extra})}
 function type(text,x,y,w,h,size,color,extra={}){shape(text,x,y,w,h,color,{kind:'text',text,size,weight:700,...extra})}
 function sun(x,y,d,color,more={}){shape('Sun',x,y,d,d*16/9,color,{kind:'ellipse',...more})}
 const metro=id==='metro',west=id==='range',ink=west?'#f9e5bd':'#f3f5f4',accent=metro?'#55e1bf':west?'#ffb153':'#ff3b39';
 v.layers=a;delete v.motion;v.image='';v.background=metro?'#101b2e':west?'#391716':'#090b0e';
 v.title='';v.style={baked_title:true,fade_ms:260,fade_curve:'out',selection:accent,marker:metro?'top':west?'rail':'corners',gradient:metro?'#35465e':west?'#120e0b':'#281115',angle:155};
 const names=['Resume','Start Game','Map','Statistics','Brief','Options','Quit Game'];
 Object.keys(v.entries).forEach((key,i)=>{
  const e=v.entries[key];
  Object.assign(e,{label:west?names[i]:names[i].toUpperCase(),x:metro?5+i*12.95:west?7:9,y:metro?19:west?28+i*7.7:30+i*7.9,w:metro?12.45:west?26:28,size:metro?1.15:west?2.36:1.95,color:ink,fill:metro?'#0e1624':'#18181e',opacity:1,font:west?'serif':'sans',style:{no_fill:!metro,align:metro?'center':'left',weight:700,tracking:metro ? .04:.07}})
 });
 if(metro){
  type('San Andreas',5,4,60,12,4.6,ink,{tracking:-.2});
  type('SINGLE PLAYER',70,6,25,4,1.1,accent,{align:'right',tracking:.2});
  type('GAME PAUSED',70,10,25,4,1,ink,{align:'right',weight:400});
  shape('Sky',5,26,90,62,'#496387',{end:'#ffa886',angle:175});
  sun(62,32,22,'#ffe7bb',{end:'#f89a83'});
  for(let i=0;i<19;i++){
   const h=7+((i*17)%19);
   shape('Distant block '+i,5+i*4.7,79-h,4.8,h,'#46465e',{opacity:.8})
  }
  for(let i=0;i<14;i++){
   const h=10+((i*11)%27);
   shape('Skyline '+i,5+i*6.4,88-h,6.6,h,'#182135',{end:'#101927',angle:180});
   if(i%2)shape('Roof light '+i,5.6+i*6.4,89-h,4.5,.36,'#fea579')
  }
  shape('Caption panel',5,66,40,22,'#0d1925',{opacity:.94,kind:'wedge'});
  type('LOS SANTOS',8,69,33,5,1.12,accent,{tracking:.32});
  type('Downtown',8,73,32,11,3.6,ink,{tracking:-.1});
  type('SAN ANDREAS    /    STATEWIDE',5,91,55,4,.98,ink,{tracking:.14});
 }else if(west){
  shape('Dusk',35,0,65,100,'#882c21',{end:'#ef9e51',angle:165});
  sun(53,11,38,'#ffd690');
  for(let i=0;i<8;i++)shape('Haze '+i,38+i*3,30+i*3,68,.35+i*.13,'#cc6938',{opacity:.5});
  for(let i=0;i<4;i++){
   const x=39+i*18,y=[45,55,38,51][i];
   shape('Mesa '+i,x,y,9,36,'#7c3023');
   shape('Ridge '+i,x-3,y+9,16,41,'#7c3023',{rotate:10})
  }
  shape('Near hills',29,65,90,55,'#49201b',{rotate:-10});
  shape('Ground',21,77,96,40,'#1b1210',{rotate:8});
  shape('Menu backing',-9,-8,48,120,'#19110f',{rotate:3});
  shape('Gold seam',38,-8,.23,118,accent,{rotate:3});
  type('S A N   A N D R E A S',7,7,29,5,1.15,accent,{font:'serif'});
  type('Paused',7,11,30,13,5.1,ink,{font:'serif'});
  for(let i=0;i<8;i++)shape('Rule '+i,7,26.5+i*7.7,25,.15,'#926443');
  type('BONE COUNTY',49,81,44,10,3.2,ink,{font:'serif',align:'right',tracking:.22});
  type('THE DESERT',50,90,43,4,1,accent,{align:'right',tracking:.32})
 }else{
  for(let i=0;i<11;i++)shape('Scan line '+i,47+i*4,-15,.08,135,'#ce3b3d',{rotate:20,opacity:.35});
  for(let i=0;i<6;i++)shape('Shard '+i,49+i*7,5+i*8,13,89-i*6,i%2?'#88151f':'#f93435',{kind:'wedge',rotate:21,end:'#240c13',angle:165});
  sun(53,19,33,'',{stroke:'#ffbcb0',thickness:.12,opacity:.75});
  sun(56,24.33,27,'',{stroke:'#ffbcb0',thickness:.06,opacity:.66});
  type('SA',48,24,42,46,19,ink,{align:'center',tracking:-1,weight:900});
  shape('Menu cut',-5,-1,55,103,'#101115',{kind:'wedge'});
  type('SYSTEM   /   HOLD',7,6,34,5,1.1,accent,{font:'mono',tracking:.24});
  type('PAUSED',7,11,36,15,6,ink,{tracking:-.21,weight:900});
  for(let i=0;i<7;i++)type('0'+(i+1),6,30+i*7.9,3,6,1.1,accent,{font:'mono'});
  shape('Baseline',6,90,88,.25,accent);
  type('SAN ANDREAS',6,92,50,4,1.1,ink,{tracking:.25});
  type('OFFLINE',75,92,19,4,1.1,ink,{align:'right',font:'mono'})
 }
}
document.getElementById('compose').onclick=()=>{
 const id=$('composition').value;if(!id)return alert("Choose a pause layout first.");
 if(!confirm('Replace page 41 appearance and labels with this editable layout? Undo restores your edits.'))return;
 remember();sharedMode=false;pauseDesign(id);artPanel.open=false;setPage(41)
};

// Keep the native positions, text, page-specific images, fonts and widget records.
// The shared trim is tagged by its reserved layer name for repeatable restyling.
function styleSubmenus(id){
 const metro=id==='metro',west=id==='range';
 const palette=metro?['#101b2e','#304969','#55e1bf','#f3f5f4','#0e1624','top']:
 west?['#391716','#120e0b','#ffb153','#f9e5bd','#211312','rail']:
 ['#090b0e','#351217','#ff3b39','#f3f5f4','#18181e','corners'];
 const [bg,end,accent,ink,fill,marker]=palette;
 const targets=Array.from({length:41},(_,i)=>i).filter(i=>i!==5);
 const trim=(theme.shared_layers||[]).filter(l=>!l.name?.startsWith('Preset trim / '));
 if(trim.length>60)return alert('Leave room for four shared frame layers.');
 remember();
 const add=(name,x,y,w,h,color,other={})=>trim.push({name:'Preset trim / '+name,kind:'panel',x,y,w,h,color,opacity:1,pages:targets,...other});
 add('edge',0,0,100,.55,accent);
 add('foot',0,99.2,100,.8,accent,{opacity:.45});
 if(metro){
  add('band',0,0,100,14,fill,{opacity:.55});
  add('divider',0,14,100,.15,accent,{opacity:.5})
 }else if(west){
  add('sun',69,-12,44,78,accent,{kind:'ellipse',opacity:.095});
  add('seam',97,0,.15,100,accent,{opacity:.75})
 }else{
  add('shard',75,-10,21,125,accent,{kind:'wedge',rotate:20,opacity:.16});
  add('stripe',85,-10,.35,125,accent,{rotate:20,opacity:.8})
 }
 theme.shared_layers=trim;
 for(const n of targets){
  const p=theme.pages[n];p.background=bg;p.title_color=ink;
  p.style={...p.style,gradient:end,angle:155,marker,selection:accent,fade_ms:260,fade_curve:'out',native_tint:ink,slider_fill:accent,slider_empty:end,panel_fill:fill,panel_color:ink};
  for(const e of Object.values(p.entries)){
   e.fill=fill;e.color=ink;
   e.style={...e.style,gradient:metro?'#243348':fill,angle:110,native_color:ink,border:accent,border_width:west ? .055:0}
  }
 }
 sharedMode=false;artPanel.open=false;setPage(33)
}
document.getElementById('skin-pages').onclick=()=>{
 const id=$('composition').value;if(!id)return alert('Choose a pause layout first.');
 if(confirm('Apply matching colors, frame and selection styles to pages 0–40 except Map? Existing positions and artwork stay in place.'))styleSubmenus(id)
};

function editMotionKeys(a){
 const dialog=document.createElement('dialog');
 dialog.style.cssText='width:min(660px,90vw);background:#15202a;color:#ebf4ff;border:1px solid #547487;border-radius:12px;padding:22px';
 dialog.innerHTML='<h2>Element timeline</h2><p>Linear interpolation over one loop. Use matching endpoints for a seamless repeat.</p><section></section><p role="alert"></p>';
 const keys=a.keys?.map(k=>({...k}))||[0,50,100].map(at=>({at,dx:at===50?a.dx:0,dy:at===50?a.dy:0,opacity:at===50?a.opacity:100,scale:at===50?a.scale:100}));
 const rows=dialog.querySelector('section'),error=dialog.querySelector('[role=alert]');
 function drawKeys(){
  rows.replaceChildren();
  keys.forEach((k,i)=>{
   const row=document.createElement('div');row.style.cssText='display:grid;grid-template-columns:repeat(5,1fr) 50px;gap:8px;align-items:end;margin:10px 0';
   for(const [field,title,min,max] of [['at','Time %',0,100],['dx','X %',-100,100],['dy','Y %',-100,100],['scale','Scale %',10,300],['opacity','Opacity %',0,100]]){
    const l=document.createElement('label'),input=document.createElement('input');
    l.textContent=title;input.type='number';input.min=min;input.max=max;input.required=true;input.value=k[field];input.style.width='100%';
    input.disabled=field==='at'&&(i===0||i===keys.length-1);
    input.oninput=()=>k[field]=input.valueAsNumber;l.append(input);row.append(l);
   }
   if(i&&i<keys.length-1)row.append(button('×',()=>{keys.splice(i,1);drawKeys()}));
   rows.append(row);
  });
 }
 drawKeys();
 dialog.append(button('Insert key',()=>{
  if(keys.length===32){error.textContent='Maximum 32 keys.';return}
  let j=1;
  for(let i=2;i<keys.length;i++)if(keys[i].at-keys[i-1].at>keys[j].at-keys[j-1].at)j=i;
  keys.splice(j,0,{...keys[j-1],at:Math.floor((keys[j].at+keys[j-1].at)/2)});drawKeys();
 }),button('Apply timeline',()=>{
  for(const n of rows.querySelectorAll('input'))if(!n.reportValidity())return;
  if(keys.some((k,i)=>i&&k.at<=keys[i-1].at)){error.textContent='Times must increase from 0 to 100.';return}
  remember();a.keys=keys;dialog.close();render();
 }),button('Cancel',()=>dialog.close()));
 document.body.append(dialog);dialog.onclose=()=>dialog.remove();dialog.showModal();
}
