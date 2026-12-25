'use strict';
let selectedWidget='';
function staticMapTilePage(p){return [1,6,15,19,22,23,24,25,28,29,30,32,34,35,37,41].includes(p)}
function nativeMapSlot(p){return pages[p].entries.find(e=>e.action_id===5&&e.target_page===5)?.slot}
// The clickable tile is the existing Map action, not a decorative overlay or a new dispatch.
function mapTileLayout(v,mapSlot,image){
 const entry=v.entries[String(mapSlot)];
 if(!entry||!image)return false;
 const others=Object.entries(v.entries).filter(([k])=>k!==String(mapSlot));
 if(others.length>8)return false;
 const step=Math.min(9,65/Math.max(1,others.length));
 others.forEach(([,a],i)=>{
  a.x=7;a.y=19+i*step;a.w=49;a.size=Math.min(a.size,2.4);
  if(a.style)delete a.style.button_height
 });
 Object.assign(entry,{x:62,y:18,w:32,size:2,opacity:1,font:'sans',fill:'#101820',color:'#ffffff'});
 entry.style={...entry.style,button_height:60,label_image:image,no_fill:false,align:'center',radius:.3,border:'#8496a5',border_width:.12};
 return true
}
async function mapArtwork(){
 if(!window.HUDI_MAP_PREVIEW)throw Error('Import GTA SA or models/fronten2.txd first, or add a normal image layer with your own map.');
 const response=await fetch(window.HUDI_MAP_PREVIEW);
 if(!response.ok)throw Error('Map texture unavailable; import fronten2.txd again.');
 return await new Promise((resolve,reject)=>{response.blob().then(blob=>{const r=new FileReader();r.onload=()=>resolve(r.result);r.onerror=reject;r.readAsDataURL(blob)},reject)})
}
async function addMapOverview(clickable,providedImage){
 const current=theme,page=pid;
 try{
  const image=providedImage||await mapArtwork();
  if(current!==theme||page!==pid)return;
  if(clickable){
   const mapSlot=nativeMapSlot(page);
   if(mapSlot===undefined||!staticMapTilePage(page))return;
   if(!confirm('Place the existing Map action in a large clickable tile and arrange the other buttons on the left?'))return;
   remember();
   if(!mapTileLayout(q(),mapSlot,image)){state('Map tile layout unavailable.');return}
   if(page===41){q().style=q().style||{};q().style.map_overview_player=true;q().style.map_overview_waypoint=true;q().style.map_overview_blips=true;q().style.map_overview_centered=true}
   slot=mapSlot;selectedWidget='';artPanel.open=false;render();
   state('Map overview tile added. Its native action still opens the interactive Map page.');
  }else{
   const a=q().layers||[];
   if(a.length>=64)throw Error('64 layers per page limit');
   remember();q().layers=a;
   artIndex=a.push({kind:'image',name:'Map overview',x:69,y:22,w:27,h:48,opacity:1,image,fit:'contain',stroke:'#8496a5',thickness:.1})-1;
   sharedMode=false;selectedWidget='';artPanel.open=true;render();
   state('Map overview added as an editable image layer. It is not live or clickable.');
  }
 }catch(err){state(String(err))}
}
function widgetSpecs(){
 const groups=[];
 function add(key,name,values,min=20,minH=min){
  const [x,y,w,h]=values;
  const max=key==='content_widget'&&pid!==33||key==='map_widget'?80:95;
  groups.push({key,name,min,minH,max,defaults:{x,y,w,h,enabled:true}})
 }
 if(staticMapTilePage(pid)&&q().pause_map_widget)add('pause_map_widget','Live map preview',[65,18,30,60],5);
 if(pid===3)add('radio_widget','Radio stations',[5,87,90,10],5);
 if(pid===5)add('map_widget','Map viewport',[7,15,86,69]);
 if(pid===0)add('content_widget','Statistics panel',[42,12,53,76]);
 if(pid===2)add('content_widget','Brief panel',[7,18,86,60]);
 if(pid===33)add('content_widget','Extension rows',[7,87,86,10],5);
 if(pid===38)add('content_widget','Key bindings',[5,15,90,80]);
 if(liveTextPages.includes(pid))add('helper_widget','Control hints',[45,93,52,6],5,3);
 return groups
}
function widgetRect(el,v){
 Object.assign(el.style,{left:v.x+'%',top:v.y+'%',width:v.w+'%',height:v.h+'%'})
}
function gridShape(w,h){
 let best=0,columns=0,rows=0;
 for(let c=1;c<=12;c++){
  const r=Math.ceil(12/c),side=Math.min(w/c,h/r);
  if(side>best+.001||(side>=best-.001&&c*r<columns*rows)){best=side;columns=c;rows=r}
 }
 return {columns,rows,cell:best}
}
function layoutStations(el,r){
 const w=r.w*16,h=r.h*9,{columns,rows,cell}=gridShape(w,h);
 el.dataset.grid=columns+' × '+rows;
 el.querySelectorAll('[data-station]').forEach((sp,i)=>{
  const row=Math.floor(i/columns),used=Math.min(columns,12-row*columns);
  widgetRect(sp,{x:50+(i%columns-used/2+.04)*cell*100/w,y:50+(row-rows/2+.04)*cell*100/h,w:92*cell/w,h:92*cell/h})
 })
}
function fitMap(el,r){
 const image=el.querySelector('.map-frame img');if(image)image.style.objectFit=q().map_effects?.stretch?'fill':'contain';
 if(q().map_effects?.stretch){widgetRect(el.querySelector('.map-frame'),{x:0,y:0,w:100,h:100});return}
 const w=Math.min(r.w,r.h);
 widgetRect(el.querySelector('.map-frame'),{x:50-50*w/r.w,y:50-50*w/r.h,w:100*w/r.w,h:100*w/r.h})
}
function fitPausePreview(el,r){
 const e=q().map_effects||{},im=el.querySelector('.map-frame img');
 if(e.viewport){
  widgetRect(el.querySelector('.map-frame'),{x:0,y:0,w:100,h:100});
  const side=Math.max((e.zoom||180)*9/100,r.w*16/100,r.h*9/100),w=r.w*16/100,h=r.h*9/100;
  if(im){im.style.objectFit='fill';im.style.width=100*side/w+'%';im.style.height=100*side/h+'%';im.style.left=-(side-w)/w*(e.pan_x??50)+'%';im.style.top=-(side-h)/h*(e.pan_y??50)+'%';im.style.maskImage='none';applyMapEdgeMask(el.querySelector('.map-frame'),e)}
  return
 }
 if(im){im.style.width='100%';im.style.height='100%';im.style.left='0';im.style.top='0'}
 const image=el.querySelector('.map-frame img');if(image)image.style.objectFit=q().map_effects?.stretch?'fill':'contain';
 if(q().map_effects?.stretch){widgetRect(el.querySelector('.map-frame'),{x:0,y:0,w:100,h:100});return}
 const side=Math.min(r.w*16,r.h*9);
 widgetRect(el.querySelector('.map-frame'),{x:50-50*side/(r.w*16),y:50-50*side/(r.h*9),w:100*side/(r.w*16),h:100*side/(r.h*9)})
}
function drawWidget(stage,key){
 const spec=widgetSpecs().find(s=>s.key===key);if(!spec)return;
 const radio=key==='radio_widget',r=q()[key]||spec.defaults;
 const el=document.createElement('div');el.dataset.widget=key;el.className='map-widget '+(radio?'station-grid':'map-bounds');widgetRect(el,r);
 if(radio){
  for(let i=1;i<=12;i++){
   const sp=document.createElement('span');sp.dataset.station=i;sp.title='Station '+i+' · double-click for artwork';
   if(q().radio_icons?.[i]){const img=new Image();img.src=q().radio_icons[i];sp.append(img)}
   else sp.textContent=String(i).padStart(2,'0');
   sp.ondblclick=()=>openStation(i);
   el.append(sp)
  }
 }else{
  const frame=document.createElement('div');frame.className='map-frame';
  const authored=key==='map_widget'?q().style?.main_art:key==='pause_map_widget'&&r.art,reference=authored||window.HUDI_MAP_PREVIEW||(key==='map_widget'&&window.HUDI_STARTER_MAPS?.watered);
  if((key==='map_widget'||key==='pause_map_widget')&&!reference){applyMapEdgeMask(frame,q().map_effects);if(q().map_effects)el.style.background='transparent'}
  if(reference){const im=new Image();im.src=reference;im.alt='Imported map reference';frame.append(im);if(key==='map_widget'||key==='pause_map_widget'){if(authored){im.style.opacity='1';applyMapEdgeMask(im,q().map_effects)}else previewMapEffects(im,q().map_effects);if(authored||q().map_effects){frame.style.background='transparent';el.style.background='transparent'}}}
  const caption=document.createElement('span');caption.textContent=key==='pause_map_widget'?(authored?'Custom map · PNG alpha':'Native map preview · reference artwork'):r.enabled?(q().style?.full_map?'Fullscreen · framed layout retained':authored?'World PNG · live map':'Live map · reference preview'):'Native full screen · drag to enable';frame.append(caption);el.append(frame)
 }
 const layout=radio?layoutStations:key==='pause_map_widget'?fitPausePreview:fitMap;
 layout(el,r);
 const handle=document.createElement('b');handle.className='map-handle';handle.title='Resize '+spec.name;el.append(handle);stage.append(el);
 el.onpointerdown=ev=>{
  if(ev.button!==0)return;
  ev.preventDefault();ev.stopPropagation();
  const bounds=stage.getBoundingClientRect(),resize=ev.target===handle,start={...r};
  let moved=false;
  (ev.target.closest("[data-station]")||el).setPointerCapture(ev.pointerId);
  el.onpointermove=e=>{
   const dx=(e.clientX-ev.clientX)/bounds.width*100,dy=(e.clientY-ev.clientY)/bounds.height*100;
   if(!moved&&Math.abs(dx)+Math.abs(dy)<.18)return;
   if(!moved){remember();moved=true;q()[key]={...start,enabled:true};if(resize&&key==='pause_map_widget')q().map_effects={...q().map_effects,stretch:false,viewport:true};else if(resize&&key==='map_widget')q().map_effects={...q().map_effects,stretch:true}}
   const v=q()[key];
   if(resize){
    v.w=Math.max(spec.min,Math.min(100-v.x,start.w+dx));v.h=Math.max(spec.minH,Math.min(100-v.y,start.h+dy))
   }else{
    v.x=Math.max(0,Math.min(spec.max,100-v.w,start.x+dx));v.y=Math.max(0,Math.min(spec.max,100-v.h,start.y+dy))
   }
   widgetRect(el,v);layout(el,v)
  };
  el.onpointerup=el.onpointercancel=()=>{
   el.onpointermove=null;selectedWidget=key;
   if(moved)render();else renderElements()
  }
 }
}
function openStation(i){
 radioArtIndex=i;render();
 const d=[...$('text-page-props').querySelectorAll('details')].find(d=>d.querySelector('summary')?.textContent.includes('Individual radio'));
 if(d){d.open=true;d.scrollIntoView({block:'start'})}
}
function renderElements(){
 const groups=widgetSpecs(),list=$('widget-list'),d=$('widget-fields');
 list.replaceChildren();d.replaceChildren();
 const spec=groups.find(s=>s.key===selectedWidget);
 $('widget-inspector').hidden=!spec;
 if(staticMapTilePage(pid)&&!q().pause_map_widget){list.append(button('Add live map preview (SkyUI style)',addLivePreview));if(previewWidgetClip)list.append(button('Paste live map preview',pasteLivePreview));}
 renderElementPicker();
 if(pid!==5)list.append(button('Add map overview',()=>addMapOverview(false)));
 if(staticMapTilePage(pid)&&nativeMapSlot(pid)!==undefined){
  list.append(button('Create clickable map tile',()=>addMapOverview(true)));
  const upload=button('Create tile from PNG',()=>{
   const file=document.createElement('input');file.type='file';file.accept='image/png';
   const page=pid,original=theme;
   file.onchange=async()=>{try{
    const image=file.files?.[0];if(!image)return;
    if(image.type!=='image/png'||image.size>12000000)throw Error('Choose a PNG under 12 MB.');
    const data=await new Promise((resolve,reject)=>{const rd=new FileReader();rd.onload=()=>resolve(rd.result);rd.onerror=reject;rd.readAsDataURL(image)});
    const pic=new Image();pic.src=data;await pic.decode();if(!pic.naturalWidth||pic.naturalWidth!==pic.naturalHeight)throw Error('Choose a square north-up full-world map PNG.');
    if(page===pid&&original===theme)await addMapOverview(true,data);
   }catch(err){state(String(err))}};file.click()
  });list.append(upload)
 }
 if(pid===41&&(q().style?.map_overview_player||q().style?.map_overview_waypoint||q().style?.map_overview_blips||(q().entries['2']?.style?.button_height&&q().entries['2'].style.label_image))){
  list.append(button('Map tile marker',()=>{selectedWidget='map_overview';renderElements()}));
  if(selectedWidget==='map_overview'){
   $('widget-inspector').hidden=false;$('widget-heading').textContent='Live map markers';
   const style=q().style||(q().style={});
   makeStyleFields(d,style,[['map_overview_player','Show live player position','checkbox',false],['map_overview_waypoint','Show current waypoint','checkbox',false],['map_overview_waypoint_color','Waypoint color','color','#ffb44d'],['map_overview_size','Marker size % of map','number',3,1,8],['map_overview_color','Player marker color','color','#4deeff'],['map_overview_blips','Show live coordinate blips','checkbox',false],['map_overview_blip_color','Coordinate blip color','color','#d9e7ef'],['map_overview_blip_size','Coordinate blip size %','number',2,1,8],['map_overview_centered','Center map artwork','checkbox',false],['map_overview_zoom','Map zoom %','number',100,100,400],['map_overview_pan_x','Map pan horizontal %','number',50,0,100],['map_overview_pan_y','Map pan vertical %','number',50,0,100]]);
   d.append(button('Reset map crop',()=>{remember();delete style.map_overview_zoom;delete style.map_overview_pan_x;delete style.map_overview_pan_y;render()}));
   const ids=document.createElement('label');ids.textContent='Coordinate sprite allow-list (blank = all)';
   const idsInput=document.createElement('input');idsInput.type='text';idsInput.placeholder='e.g. 8, 12, 15, 24';idsInput.value=(style.map_overview_sprite_ids||[]).join(', ');
   idsInput.onchange=()=>{const raw=idsInput.value.trim();const values=raw?raw.split(/[ ,]+/).map(Number):[];
    if(values.some(id=>!Number.isInteger(id)||id<1||id>63||id===41)||new Set(values).size!==values.length){state('Use unique sprite IDs 1–63 except 41 (waypoint).');return}
    remember();if(values.length)style.map_overview_sprite_ids=values;else delete style.map_overview_sprite_ids;render()};
   ids.append(idsInput);d.append(ids);
   const note=document.createElement('small');note.textContent='Requires a square, north-up PNG of the whole SA map. Coordinate blips use the native visibility and discovery filters, rendered as generic diamonds. Entity blips and contact points are excluded. Preview markers are examples, not actual game coordinates.';d.append(note);
   d.append(button('Disable markers',()=>{remember();delete style.map_overview_player;delete style.map_overview_waypoint;delete style.map_overview_waypoint_color;delete style.map_overview_blips;delete style.map_overview_blip_color;delete style.map_overview_blip_size;delete style.map_overview_sprite_ids;delete style.map_overview_centered;delete style.map_overview_zoom;delete style.map_overview_pan_x;delete style.map_overview_pan_y;delete style.map_overview_size;delete style.map_overview_color;selectedWidget='';render()}));
   return;
  }
 }
 for(const s of groups)list.append(button(s.name,()=>{
  selectedWidget=s.key;artPanel.open=false;render();$('widget-inspector').parentElement.scrollTop=0
 },s===spec));
 for(const el of $('stage').querySelectorAll('[data-widget]'))el.classList.toggle('selected',el.dataset.widget===selectedWidget);
 if(!spec)return;
 const k=spec.key,r=q()[k]||spec.defaults;
 $('widget-heading').textContent=spec.name;
 function change(p){
  remember();const v={...r,...p,enabled:true};
  v.w=Math.max(spec.min,Math.min(100,v.w));v.h=Math.max(spec.minH,Math.min(100,v.h));
  v.x=Math.min(spec.max,100-v.w,Math.max(0,v.x));v.y=Math.min(spec.max,100-v.h,Math.max(0,v.y));
  q()[k]=v;if((p.w!==undefined||p.h!==undefined)&&k==='pause_map_widget')q().map_effects={...q().map_effects,stretch:false,viewport:true};else if((p.w!==undefined||p.h!==undefined)&&k==='map_widget')q().map_effects={...q().map_effects,stretch:true};render()
 }
 const grid=document.createElement('div');grid.className='widget-grid';
 for(const [key,name] of Object.entries({x:'Left %',y:'Top %',w:'Width %',h:'Height %'})){
  const label=document.createElement('label'),i=document.createElement('input');label.textContent=name;
  i.type='number';i.step='.1';i.min=key==='w'?spec.min:key==='h'?spec.minH:0;i.max=key==='x'||key==='y'?spec.max:100;
  i.value=Math.round(r[key]*100)/100;i.onchange=()=>{if(i.value.trim()===''||!Number.isFinite(Number(i.value))){renderElements();return}change({[key]:Number(i.value)})};label.append(i);grid.append(label)
 }
 d.append(grid);
 if(k==='map_widget'||k==='pause_map_widget'){
  const stretch=!!q().map_effects?.stretch;
  const mode=(value)=>{remember();q().map_effects={...q().map_effects,stretch:value===1,viewport:value===2};render()};
  if(k==='pause_map_widget')d.append(button('Expand viewport (no distortion)',()=>mode(2),!!q().map_effects?.viewport));
  d.append(button('Stretch texture',()=>mode(1),stretch),button('Fit whole map',()=>mode(0),!stretch&&!q().map_effects?.viewport));
  const aspect=document.createElement('small');aspect.textContent=q().map_effects?.viewport?'Viewport: widening reveals more map at the same scale.':stretch?'Stretch: map fills the rectangle with distortion.':'Fit: show the whole original map.';d.append(aspect)
 }
 for(const factor of [.9,1.1])d.append(button(factor<1?'−10%':'+10%',()=>{
  const w=Math.min(100,r.w*factor),h=Math.min(100,r.h*factor);
  change({w,h,x:r.x+(r.w-w)/2,y:r.y+(r.h-h)/2})
 }));
 d.append(button('Center',()=>change({x:(100-r.w)/2,y:(100-r.h)/2})),button('Reset box',()=>change(spec.defaults)));
 const info=document.createElement('small');info.style.display='block';
 if(k==='radio_widget'){
  const g=gridShape(r.w*16,r.h*9);
  info.textContent=g.columns+' columns × '+g.rows+' rows · automatic wrap';
  d.append(button('Bottom strip',()=>change(spec.defaults)),button('Right grid',()=>change({x:75,y:18,w:22,h:67})),button('Station artwork',()=>openStation(radioArtIndex)))
  const rows=Object.values(q().entries);
  if(r.x>=35&&rows.length&&rows.some(t=>t.x+t.w>r.x-2)){
   info.textContent+=' · check row overlap';
   d.append(button('Fit rows to left',()=>{
    const left=Math.min(...rows.map(t=>t.x)),right=Math.max(...rows.map(t=>t.x+t.w));
    const start=Math.max(0,Math.min(5,left)),scale=Math.min(1,(r.x-2-start)/(right-left));
    if(!Number.isFinite(scale)||scale<=0||rows.some(t=>t.w*scale<5)){state('Make more room for the audio rows first.');return}
    remember();
    for(const t of rows){t.x=start+(t.x-left)*scale;t.w*=scale}
    render()
   }))
  }
 }else if(k==='pause_map_widget'){
  info.textContent=pid===41?'Click the preview in-game to open the native Map page. Drag or resize here; keep clear of buttons.':'Read-only map preview with live markers when available. Drag or resize; keep clear of buttons.';
  makeStyleFields(d,r,[['player','Show player','checkbox',true],['waypoint','Show waypoint','checkbox',true],['blips','Show coordinate blips','checkbox',true]]);
  if(pid===41)makeStyleFields(d,r,[['read_only','Disable click to open Map','checkbox',false]]);
  if(window.HUDI_STARTER_MAPS?.waterless)d.append(button('Use HD transparent map',()=>{remember();r.art=window.HUDI_STARTER_MAPS.waterless;render()}));
  if(window.HUDI_STARTER_MAPS?.watered)d.append(button('Use HD map with water',()=>{remember();r.art=window.HUDI_STARTER_MAPS.watered;render()}));
  d.append(button('Use custom map PNG in game' ,()=>importNativeMapArt(r)),button('Restore native map artwork',()=>{remember();delete r.art;render()}));
  if(r.art){const note=document.createElement('small');note.textContent='Custom PNG alpha is authoritative. Water key/recolor do not change it. Zoom, edge fades and live markers still apply.';d.append(note)}
  mapEffectControls(d);
  d.append(button('Copy map widget',()=>{previewWidgetClip=JSON.parse(JSON.stringify({widget:r,effects:q().map_effects}));renderElements();state('Map widget copied. Select another compatible page and paste it.')}));
  if(previewWidgetClip)d.append(button('Replace map widget from clipboard',()=>{if(confirm('Replace this map widget and its effects? Existing menu buttons are unchanged.'))pasteLivePreview(true)}));
  d.append(button('Make room on left',()=>{
   const entries=Object.values(q().entries),right=r.x-2;if(right<20){state('Move preview to the right first.');return}
   remember();for(const a of entries){a.x=7;a.w=Math.min(a.w,right-7)}render()
  }),button('Remove live map preview',()=>{remember();delete q().pause_map_widget;delete q().map_effects;selectedWidget='';render()}));
 }else if(k==='map_widget'){
  info.textContent='Keep Back outside the framed layout. Fullscreen uses native Back or Esc.';
  d.append(button('Configure map and preview',()=>configureMap()),button('Import world PNG',()=>importNativeMapArt(q().style,true)));
  if(q().style?.main_art)d.append(button('Restore native terrain',()=>{remember();delete q().style.main_art;render()}));
  mapEffectControls(d);
  d.append(button('Wide map',()=>change({x:7,y:15,w:86,h:69})),button('Compact map',()=>change({x:35,y:15,w:60,h:60})),button('Native full screen',()=>{remember();q()[k]={...r,enabled:false};render()}));
  d.append(button('Fit 16:9',()=>{remember();q().map_effects={...q().map_effects,stretch:false};render()}));
  const style=q().style||(q().style={});
  const appearance=document.createElement('details');appearance.open=true;
  const summary=document.createElement('summary');summary.textContent='Native map appearance';appearance.append(summary);
  makeStyleFields(appearance,style,[
   ['map_hide_legend','Hide legend','checkbox',false],
   ['map_hide_blips','Hide native blips','checkbox',false],
   ['map_hide_gangs','Hide gang territories','checkbox',false],
   ['map_icon_scale','Radar sprite scale %','number',100,50,200],
   ['map_icon_opacity','Radar sprite opacity %','number',100,0,100],
   ['map_icon_tint','Radar sprite tint','color','#ffffff'],
   ['map_background','Viewport background','color',q().background]
  ]);
  const legend=document.createElement('details');legend.open=!!style.map_legend_scale||!!style.map_legend_icon||!!style.map_legend_hidden?.length||style.map_legend_x!=null||style.map_legend_y!=null;
  const title=document.createElement('summary');title.textContent='Legend panel';legend.append(title);
  makeStyleFields(legend,style,[['map_legend_x','Left % of map viewport','number',5,0,100],['map_legend_y','Top % of map viewport','number',60,0,100],['map_legend_fill','Legend background','color','#000000'],['map_legend_opacity','Legend opacity %','number',75,0,100]]);
  legend.append(button('Top',()=>{remember();style.map_legend_x=5;style.map_legend_y=8;render()}),button('Bottom',()=>{remember();style.map_legend_x=5;style.map_legend_y=90;render()}),button('Native position / background',()=>{remember();for(const k of ['map_legend_scale','map_legend_x','map_legend_y','map_legend_fill','map_legend_opacity'])delete style[k];render()}));
  function iconFields(parent,icon){
   makeStyleFields(parent,icon,[['scale','Icon scale %','number',100,50,200],['opacity','Icon opacity %','number',100,0,100]]);
   const label=document.createElement('label');label.textContent='Icon tint';
   const tint=document.createElement('input');tint.type='color';tint.value=icon.tint;
   tint.onchange=()=>{remember();icon.tint=tint.value;render()};label.append(tint);parent.append(label);
  }
  const defaults=()=>({scale:100,opacity:100,tint:'#ffffff'});
  makeStyleFields(legend,style,[['map_legend_scale','Whole legend scale %','number',100,50,175]]);
  if(style.map_legend_icon)iconFields(legend,style.map_legend_icon);
  legend.append(button(style.map_legend_icon?'Restore legend icons':'Customize legend icons',()=>{
   remember();if(style.map_legend_icon)delete style.map_legend_icon;else style.map_legend_icon=defaults();render();
  }));
  const radar=document.createElement('details'),summaryRadar=document.createElement('summary');
  summaryRadar.textContent='Radar overrides by sprite ID';radar.open=!!style.map_radar_icons;radar.append(summaryRadar);
  const picker=document.createElement('select');picker.setAttribute('aria-label','Radar sprite ID');
  for(let id=1;id<=63;id++)if(!style.map_radar_icons?.[id])picker.add(new Option(id+' · '+radarNames[id],String(id)));
  if(picker.options.length)radar.append(picker,button('Add radar override',()=>{
   remember();(style.map_radar_icons??={})[picker.value]={scale:style.map_icon_scale??100,opacity:style.map_icon_opacity??100,tint:style.map_icon_tint||'#ffffff'};render();
  }));
  for(const [id,icon] of Object.entries(style.map_radar_icons||{})){
   const group=document.createElement('fieldset'),cap=document.createElement('legend');cap.textContent='Sprite '+id+' · '+radarNames[id];group.append(cap);
   iconFields(group,icon);
   const removeArt=()=>{
    if(!style.map_radar_art)return;
    delete style.map_radar_art[id];
    if(!Object.keys(style.map_radar_art).length)delete style.map_radar_art;
   };
   const label=document.createElement('label'),file=document.createElement('input');
   label.textContent='Map and legend PNG · square, up to 256 px';file.type='file';file.accept='image/png';
   file.onchange=async()=>{
    const source=file.files[0];if(!source)return;
    try{
     if(source.type!=='image/png'||source.size>12000000)throw Error('Choose a square PNG up to 256 px.');
     const data=await new Promise((resolve,reject)=>{const reader=new FileReader();reader.onload=()=>resolve(reader.result);reader.onerror=()=>reject(reader.error);reader.readAsDataURL(source)});
     const img=new Image();img.src=data;await img.decode();
     if(img.naturalWidth!==img.naturalHeight||img.naturalWidth>256)throw Error('Choose a square PNG up to 256 px.');
     if(pid!==5||q().style!==style||style.map_radar_icons?.[id]!==icon)return;
     remember();(style.map_radar_art??={})[id]=data;render();
    }catch(err){file.value='';alert(String(err))}
   };
   label.append(file);group.append(label);
   if(style.map_radar_art?.[id]){
    const img=new Image();img.width=48;img.height=48;img.src=style.map_radar_art[id];img.alt='Sprite '+id;
    group.append(img,button('Restore native sprite',()=>{remember();removeArt();render()}));
   }
   group.append(button('Remove override',()=>{
    remember();removeArt();delete style.map_radar_icons[id];if(!Object.keys(style.map_radar_icons).length)delete style.map_radar_icons;render();
   }));radar.append(group);
  }
  appearance.append(button('Filter map and legend',()=>markerFilters(style)),radar);
  const hiddenLabel=document.createElement('label');hiddenLabel.textContent='Hide legend IDs (1–63)';
  const hidden=document.createElement('input');hidden.type='text';hidden.placeholder='e.g. 8, 12, 41';hidden.value=(style.map_legend_hidden||[]).join(', ');
  hidden.oninput=()=>hidden.setCustomValidity('');
  hidden.onchange=()=>{
   const ids=hidden.value.trim()?hidden.value.split(',').map(x=>x.trim()):[];
   if(ids.some(x=>!/^([1-9]|[1-5][0-9]|6[0-3])$/.test(x))||new Set(ids).size!==ids.length){
    hidden.setCustomValidity('Enter unique whole IDs from 1 to 63, separated by commas.');hidden.reportValidity();return;
   }
   remember();if(ids.length)style.map_legend_hidden=ids.map(Number);else delete style.map_legend_hidden;render();
  };
  hiddenLabel.append(hidden);legend.append(hiddenLabel);
  legend.append(button('Show all legend entries',()=>{remember();delete style.map_legend_hidden;render()}));
  const legendNote=document.createElement('small');legendNote.textContent='Hidden rows leave a gap. Radar icons stay visible. The full legend scales to fit. Icon scale is relative to the panel. Position clamps to available space; top margin reserves room for the heading. Omitted coordinates stay native.';legend.append(legendNote);appearance.append(legend);
  const terrain=document.createElement('details');terrain.open=!!(style.map_terrain_tint||style.map_water_color||style.map_unrevealed_color||style.map_unrevealed_opacity!=null);
  const terrainTitle=document.createElement('summary');terrainTitle.textContent='Map terrain & water';terrain.append(terrainTitle);
  makeStyleFields(terrain,style,[['map_terrain_tint','Terrain tint','color','#ffffff'],['map_water_color','Surround water color','color','#6f89aa'],['map_unrevealed_color','Unrevealed overlay','color','#6f89aa'],['map_unrevealed_opacity','Unrevealed opacity %','number',78,0,100]]);
  terrain.append(button('Native terrain colors',()=>{remember();for(const k of ['map_terrain_tint','map_water_color','map_unrevealed_color','map_unrevealed_opacity'])delete style[k];render()}));
  const terrainNote=document.createElement('small');terrainNote.textContent='Native capture only. Tint multiplies the tiled and overview artwork; water color changes the surround, not baked water pixels. Overlay opacity is cosmetic.';terrain.append(terrainNote);appearance.append(terrain);
  appearance.append(button('Reset map appearance',()=>{remember();for(const key of ['compact_legend','map_radar_hidden','map_hide_legend','map_hide_blips','map_hide_gangs','map_legend_scale','map_legend_icon','map_radar_art','map_radar_icons','map_icon_scale','map_icon_opacity','map_legend_hidden','map_icon_tint','map_background','map_legend_x','map_legend_y','map_legend_fill','map_legend_opacity','map_terrain_tint','map_water_color','map_unrevealed_color','map_unrevealed_opacity'])delete style[key];render()}));
  const note=document.createElement('small');note.textContent='Applies only to the live Map viewport. Icon scaling/tint affects native radar sprites, not triangle markers or the player arrow. Preview artwork is static.';appearance.append(note);
  d.append(appearance)
 }
 d.append(info)
}


function applyMapEdgeMask(el,e){
 if(!e)return;
 const edges=[['right',e.left],['left',e.right],['bottom',e.top],['top',e.bottom]].filter(x=>x[1]>0);
 if(edges.length){el.style.maskImage=edges.map(([dir,n])=>`linear-gradient(to ${dir},transparent,black ${n}%)`).join(',');el.style.maskComposite='intersect'}
}
// Editor reference only. The ASI applies matching math to the GPU texture.
// Cache processed reference artwork for inspector-only changes (position, pan,
// fade). The original reference remains untouched and is always the key source.
let mapReferenceCache=null,previewWidgetClip=null;
function cleanReferenceWater(d,e,cleanup=true){
 const src=d.data,out=new Uint8ClampedArray(src),w=d.width,h=d.height;
 const key=parseInt((e.water_color||'#728cb0').slice(1),16),rgb=[key>>16&255,key>>8&255,key&255];
 const alpha=e.key_water?(e.water_alpha??0)/100:1,t=e.tolerance??8,repl=e.replacement_color?parseInt(e.replacement_color.slice(1),16):null;
 const distance=(i,j)=>Math.max(Math.abs(src[i]-src[j]),Math.abs(src[i+1]-src[j+1]),Math.abs(src[i+2]-src[j+2]));
 const delta=i=>Math.max(Math.abs(src[i]-rgb[0]),Math.abs(src[i+1]-rgb[1]),Math.abs(src[i+2]-rgb[2]));
 const candidate=i=>{const r=src[i]-rgb[0],g=src[i+1]-rgb[1],b=src[i+2]-rgb[2];return delta(i)<=Math.min(64,t+24)&&Math.max(Math.abs(r-g),Math.abs(g-b),Math.abs(r-b))<=Math.min(16,t+4)};
 const mask=new Uint8Array(w*h),queue=new Uint32Array(w*h);let tail=0,head=0;
 const weak=i=>{
  const r=src[i]-rgb[0],g=src[i+1]-rgb[1],b=src[i+2]-rgb[2],limit=Math.min(72,t+32);
  if(delta(i)<=limit&&Math.max(Math.abs(r-g),Math.abs(g-b),Math.abs(r-b))<=Math.min(24,t+8))return true;
  const u=rgb[0]-rgb[1],v=rgb[2]-rgb[1],x=u+r-g,y=v+b-g,den=u*u+v*v,dot=x*u+y*v;
  return den>=400&&dot*100>=den*32&&dot*100<=den*175&&Math.abs(x*v-y*u)<=(Math.abs(u)+Math.abs(v))*Math.max(9,t)&&Math.abs(r+g+b)<=3*limit&&delta(i)<=limit+16;
 };
 if(cleanup&&t){
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   const n=y*w+x,i=4*n;let seed=delta(i)<=t;
   if(!seed&&candidate(i)){
    let strong=0,similar=0,total=0;
    for(let dy=-1;dy<=1;dy++)for(let dx=-1;dx<=1;dx++){
     if((!dx&&!dy)||x+dx<0||y+dy<0||x+dx>=w||y+dy>=h)continue;
     const j=4*((y+dy)*w+x+dx);total++;if(delta(j)<=t)strong++;if(candidate(j)&&distance(i,j)<=24)similar++;
    }
    seed=(strong>=3&&strong*2>=total)||(total>=3&&similar>=3&&similar*4>=total*3);
   }
   mask[n]=seed?2:weak(i)?1:0;if(seed)queue[tail++]=n;
  }
  const visit=n=>{if(mask[n]===1){mask[n]=2;queue[tail++]=n}};
  const flood=()=>{while(head<tail){const n=queue[head++],x=n%w,y=Math.floor(n/w);if(x)visit(n-1);if(x+1<w)visit(n+1);if(y)visit(n-w);if(y+1<h)visit(n+w);
   if(x&&y&&(mask[n-1]===2||mask[n-w]===2))visit(n-w-1);
   if(x+1<w&&y&&(mask[n+1]===2||mask[n-w]===2))visit(n-w+1);
   if(x&&y+1<h&&(mask[n-1]===2||mask[n+w]===2))visit(n+w-1);
   if(x+1<w&&y+1<h&&(mask[n+1]===2||mask[n+w]===2))visit(n+w+1);
  }};flood();
  for(let n=0;n<w*h;n++)if(mask[n]===1){const x=n%w,y=Math.floor(n/w);let support=0,coherent=0;
   for(let dy=-2;dy<=2;dy++)for(let dx=-2;dx<=2;dx++){
    const xx=x+dx,yy=y+dy;if(xx<0||yy<0||xx>=w||yy>=h)continue;const j=yy*w+xx;
    if(mask[j]===2)support++;if((dx||dy)&&mask[j]&&distance(j*4,n*4)<=16)coherent++;
   }
   if(support>=2||((coherent>=5||(support>=1&&coherent>=2))&&delta(n*4)<=t+28))mask[n]=3;
  }
  for(let n=0;n<w*h;n++)if(mask[n]===3){mask[n]=2;queue[tail++]=n}flood();
 }
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
  const n=y*w+x,i=4*n,mix=mask[n]===2?0:delta(i)-t,k=Math.max(0,Math.min(1,mix/2));
  if(repl!==null)for(let j=0;j<3;j++)out[i+j]=Math.round(src[i+j]*k+((repl>>(16-j*8))&255)*(1-k));
  out[i+3]=Math.round(src[i+3]*(alpha+(1-alpha)*k));
  if(!cleanup||!t||mask[n]===2||(alpha===1&&repl===null)||Math.max(src[i],src[i+1],src[i+2])<50)continue;
  let near=0,sr=0,sg=0,sb=0;
  for(let dy=-2;dy<=2;dy++)for(let dx=-2;dx<=2;dx++){
   const xx=x+dx,yy=y+dy;if(xx<0||yy<0||xx>=w||yy>=h)continue;const j=yy*w+xx;
   if(mask[j]===2&&delta(j*4)<=t+8){sr+=src[j*4];sg+=src[j*4+1];sb+=src[j*4+2];near++}
  }
  if(!near)continue;
  const wr=Math.trunc((rgb[0]*2+sr)/(near+2)),wg=Math.trunc((rgb[1]*2+sg)/(near+2)),wb=Math.trunc((rgb[2]*2+sb)/(near+2));
  const pr=src[i]-wr,pg=src[i+1]-wg,pb=src[i+2]-wb;let best=100000,a=255,fg=i;
  for(let dy=-3;dy<=3;dy++)for(let dx=-3;dx<=3;dx++){
   const xx=x+dx,yy=y+dy,dist=Math.abs(dx)+Math.abs(dy);if(!dist||dist>4||xx<0||yy<0||xx>=w||yy>=h)continue;const n2=yy*w+xx,j=n2*4;if(mask[n2]||delta(j)<t+12)continue;
   const r=src[j]-wr,g=src[j+1]-wg,b=src[j+2]-wb,den=r*r+g*g+b*b,dot=pr*r+pg*g+pb*b;if(den<1600||dot<=0||dot>=den)continue;
   const v=Math.round(dot*255/den);if(v<8||v>232)continue;const error=Math.max(Math.abs(pr-Math.trunc(r*v/255)),Math.abs(pg-Math.trunc(g*v/255)),Math.abs(pb-Math.trunc(b*v/255)));if(error>10)continue;
   const score=error*12+dist*7+Math.trunc((255-v)/16);if(score<best){best=score;a=v;fg=j}
  }
  if(a!==255){const water=repl===null?[wr,wg,wb]:[repl>>16&255,repl>>8&255,repl&255],wa=255*a,aa=Math.round(alpha*255)*(255-a),sum=wa+aa;
   for(let j=0;j<3;j++)out[i+j]=Math.round((src[fg+j]*wa+water[j]*aa)/sum);
   out[i+3]=Math.round(Math.round(sum/255)*src[i+3]/255);
  }
 }
 d.data.set(out);
}
function previewMapEffects(im,e){
 if(!e)return;
 im.style.opacity='1';if(e.stretch)im.style.objectFit='fill';
 applyMapEdgeMask(im,e);
 if(!e.key_water&&!e.replacement_color)return;
 const source=im.src,cleanup=pid!==5,signature=JSON.stringify([cleanup,!!e.key_water,e.water_color,e.tolerance,e.water_alpha,e.replacement_color]);
 if(mapReferenceCache?.source===source&&mapReferenceCache.signature===signature){im.src=mapReferenceCache.image;return}
 const apply=()=>{if(!im.isConnected||!im.naturalWidth)return;
  try{const c=document.createElement('canvas');const f=Math.min(1,1024/Math.max(im.naturalWidth,im.naturalHeight));c.width=Math.max(1,Math.round(im.naturalWidth*f));c.height=Math.max(1,Math.round(im.naturalHeight*f));const ctx=c.getContext('2d',{willReadFrequently:true});ctx.drawImage(im,0,0,c.width,c.height);const d=ctx.getImageData(0,0,c.width,c.height);cleanReferenceWater(d,e,cleanup);ctx.putImageData(d,0,0);const image=c.toDataURL('image/png');mapReferenceCache={source,signature,image};im.src=image}catch(err){state('Map reference postprocessing unavailable: '+err.message)}
 };if(im.complete)queueMicrotask(apply);else im.addEventListener('load',apply,{once:true});
}
function importNativeMapArt(widget,main=false){
 const file=document.createElement('input');file.type='file';file.accept='image/png';const page=pid,original=theme;
 file.onchange=async()=>{try{const f=file.files?.[0];if(!f)return;if(f.type!=='image/png'||f.size>12000000)throw Error('Choose a PNG under 12 MB.');const data=await new Promise((resolve,reject)=>{const r=new FileReader();r.onload=()=>resolve(r.result);r.onerror=reject;r.readAsDataURL(f)});const im=new Image();im.src=data;await im.decode();if(!im.naturalWidth||im.naturalWidth!==im.naturalHeight||im.naturalWidth>2048)throw Error('Choose a square north-up full-world PNG up to 2048 × 2048.');if(pid!==page||theme!==original||(main?q().style:q().pause_map_widget)!==widget)return;remember();if(main){widget.main_art=data;q().map_widget={...(q().map_widget||{x:7,y:15,w:86,h:69}),enabled:true}}else widget.art=data;render();state('Custom in-game map selected. Save workspace to compile the artwork. PNG alpha is retained.')}catch(err){state(String(err))}};file.click()
}
function importMapReference(){
 const file=document.createElement('input');file.type='file';file.accept='image/png';
 file.onchange=async()=>{try{const f=file.files?.[0];if(!f)return;if(f.type!=='image/png'||f.size>12000000)throw Error('Choose a square PNG under 12 MB.');const data=await new Promise((resolve,reject)=>{const r=new FileReader();r.onload=()=>resolve(r.result);r.onerror=reject;r.readAsDataURL(f)});const im=new Image();im.src=data;await im.decode();if(!im.naturalWidth||im.naturalWidth!==im.naturalHeight)throw Error('Map reference must be a square full-world PNG.');window.HUDI_MAP_PREVIEW=data;mapReferenceCache=null;render();state('Reference loaded for this editor session only; GTA still uses its native map texture.')}catch(err){state(String(err))}};file.click()
}
// Sample the unprocessed reference, not its faded/alpha-keyed preview.
function sampleMapWater(){
 if(!window.HUDI_MAP_PREVIEW){state('Load a map reference PNG or import GTA assets first.');return}
 const page=pid,original=theme,dialog=document.createElement('dialog'),im=new Image();
 dialog.style.cssText='background:#17212b;color:#edf3ef;border:1px solid #668b83;border-radius:8px;padding:14px;max-width:90vw';
 const heading=document.createElement('p');heading.textContent='Click a solid water region to sample its color (3 × 3 median).';dialog.append(heading);
 const canvas=document.createElement('canvas');canvas.style.cssText='display:block;width:min(70vh,75vw);height:auto;cursor:crosshair';dialog.append(canvas,button('Cancel',()=>dialog.close()));
 dialog.addEventListener('close',()=>dialog.remove(),{once:true});document.body.append(dialog);dialog.showModal();
 im.onload=()=>{if(!dialog.isConnected)return;canvas.width=im.naturalWidth;canvas.height=im.naturalHeight;const ctx=canvas.getContext('2d',{willReadFrequently:true});ctx.drawImage(im,0,0);
  canvas.onclick=ev=>{if(pid!==page||theme!==original){dialog.close();return}const rect=canvas.getBoundingClientRect(),x=Math.max(0,Math.min(canvas.width-1,Math.floor((ev.clientX-rect.left)*canvas.width/rect.width))),y=Math.max(0,Math.min(canvas.height-1,Math.floor((ev.clientY-rect.top)*canvas.height/rect.height)));
   const left=Math.max(0,x-1),top=Math.max(0,y-1),data=ctx.getImageData(left,top,Math.min(canvas.width-left,3),Math.min(canvas.height-top,3)).data,colors=[[],[],[]];
   for(let i=0;i<data.length;i+=4)for(let c=0;c<3;c++)colors[c].push(data[i+c]);
   const hex='#'+colors.map(a=>a.sort((x,y)=>x-y)[Math.floor(a.length/2)].toString(16).padStart(2,'0')).join('');remember();q().map_effects={...q().map_effects,key_water:true,water_color:hex};dialog.close();render();state('Sampled water key '+hex+'. Save workspace to apply.');
  };
 };im.onerror=()=>{dialog.close();state('Reference image could not be decoded.')};im.src=window.HUDI_MAP_PREVIEW;
}
function mapEffectControls(d){
 const details=document.createElement('details');details.open=true;const summary=document.createElement('summary');summary.textContent='Map transparency, color & aspect ratio';details.append(summary);
 const e=q().map_effects||{};
 // Only create a settings record when the author changes a control.
 const fields=[['key_water','Color-key water','checkbox',false],['water_color','Water key color','color','#728cb0'],['replacement_color','Replace matched water color','color','#25394a'],['tolerance','Water tolerance (0 = strict)','number',8,0,64],['water_alpha','Water opacity %','number',0,0,100],['left','Left fade %','number',0,0,50],['right','Right fade %','number',0,0,50],['top','Top fade %','number',0,0,50],['bottom','Bottom fade %','number',0,0,50]];
 // Proxy permits the existing inspector helper to commit the first change.
 const model=new Proxy(e,{set(o,k,v){q().map_effects=o;o[k]=v;return true},deleteProperty(o,k){delete o[k];return true}});
 if(q().pause_map_widget&&e.viewport)fields.unshift(['zoom','World scale (% canvas height)','number',180,50,400],['pan_x','Horizontal pan %','number',50,0,100],['pan_y','Vertical pan %','number',50,0,100]);
 makeStyleFields(details,model,fields);
 if(pid!==5)details.append(button('Clean water speckles',()=>{remember();q().map_effects={...e,key_water:true,tolerance:Math.max(12,e.tolerance??8)};render()}),button('Strict water key',()=>{remember();q().map_effects={...e,tolerance:0};render()}));
 details.append(button('Load map reference PNG',importMapReference),button('Sample water from reference',sampleMapWater));
 const preset=(l,r,t,b)=>{remember();q().map_effects={...e,left:l,right:r,top:t,bottom:b};render()};
 details.append(button('Left / right fade',()=>preset(15,15,0,0)),button('Top / bottom fade',()=>preset(0,0,15,15)),button('All sides fade',()=>preset(15,15,15,15)),button('Clear fades',()=>preset(0,0,0,0)),button('Reset map effects',()=>{remember();q().map_effects=e.viewport?{viewport:true,zoom:e.zoom,pan_x:e.pan_x,pan_y:e.pan_y}:e.stretch?{stretch:true}:undefined;render()}));
 const note=document.createElement('small');note.textContent='Water cleanup tracks water hue even when compression reduces saturation, reconnects narrow channels and estimates mixed shoreline alpha on the read-only native preview. Tolerance 0 disables cleanup; Clean water speckles increases tolerance to at least 12. Recoloring is independent of opacity. Edge fades are independent of map opacity. Preview markers remain visible. Runtime uses the actual native map.';details.append(note);d.append(details)
}

function pasteLivePreview(replace=false){
 if(!staticMapTilePage(pid)||(!replace&&q().pause_map_widget)||!previewWidgetClip)return;
 remember();const copy=JSON.parse(JSON.stringify(previewWidgetClip));if(pid!==41)delete copy.widget.read_only;q().pause_map_widget=copy.widget;q().map_effects=copy.effects;selectedWidget='pause_map_widget';render();state('Map widget pasted. Check that it does not overlap the page buttons.');
}
function addLivePreview(){
 if(!staticMapTilePage(pid)||q().pause_map_widget)return;
 remember();q().pause_map_widget={x:65,y:18,w:30,h:60,enabled:true,player:true,waypoint:true,blips:true,...(window.HUDI_STARTER_MAPS?.waterless?{art:window.HUDI_STARTER_MAPS.waterless}:{})};q().map_effects={...q().map_effects,stretch:false,viewport:true};selectedWidget='pause_map_widget';render();state('Live map preview added. Position it away from native buttons.')
}
function renderElementPicker(){
 const picker=$('add-element-picker');if(!picker)return;picker.replaceChildren();
 const add=(label,fn)=>picker.append(button(label,()=>{picker.hidePopover();fn()}));
 for(const kind of artKinds)add('Add '+kind,()=>{const a=q().layers||[];if(a.length>=64){state('64 layers per page limit');return}remember();q().layers=a;artIndex=a.push({kind,name:kind+' '+(a.length+1),x:15,y:25,w:35,h:18,opacity:1,color:kind==='text'?'#ffffff':'#435770',...(kind==='text'?{text:'New heading',size:3,weight:700}:{})})-1;sharedMode=false;selectedWidget='';artPanel.open=true;render()});
 if(staticMapTilePage(pid)&&!q().pause_map_widget){add('Live map preview (SkyUI style)',addLivePreview);if(previewWidgetClip)add('Paste live map preview',pasteLivePreview);}
 if(pid!==5)add('Decorative map artwork',()=>addMapOverview(false));
 if(staticMapTilePage(pid)&&nativeMapSlot(pid)!==undefined)add('Clickable map tile',()=>addMapOverview(true));
 for(const spec of widgetSpecs())add('Configure '+spec.name,()=>{selectedWidget=spec.key;artPanel.open=false;render()});
 const note=document.createElement('small');note.textContent='Native widgets depend on page compatibility. Existing game action slots are not duplicated.';picker.append(note)
}

// The studio camera and demo target never enter the theme or game state.
function configureMap(){
 const style={...q().style},dialog=document.createElement('dialog');
 dialog.id='map-studio';
 dialog.innerHTML='<header><strong>World map</strong><small>PAGE 05  /  PREVIEW</small></header><canvas width="960" height="540" aria-label="Sample world map"></canvas><nav></nav><section></section><footer></footer>';
 const canvas=dialog.querySelector('canvas'),ctx=canvas.getContext('2d'),controls=dialog.querySelector('section');
 const draft={full_map:!!style.full_map,gps:!!style.gps,hide_driving:!!style.hide_driving,driving_width:style.driving_width||0,map_info:!!style.map_info,route_dash:!!style.route_dash,route_width:style.route_width||3,route_edge:style.route_edge??1,route_opacity:style.route_opacity??100,route_outline:style.route_outline||"#0a141e",route_color:style.route_color||style.selection||'#ffcc66',map_terrain_tint:style.map_terrain_tint||'#ffffff',map_water_color:style.map_water_color||'#728cb0'};
 const im=new Image();
 // A fixed street example, never guess a drivable road from image colours.
 const example=[[110,938],[110,863],[163,863],[163,748],[255,748],[255,710],[342,710]].map(p=>p.map(v=>v/2048));
 const player=example[0],target=[...example.at(-1)];
 let bends=example.slice(1,-1),demo=true;
 const sample=()=>[player,...bends,target];
 let zoom=1,cx=480,cy=270,drag=null,frame=0;
 const size=()=>draft.full_map?[1020*zoom,1020*zoom]:[640*zoom,515*zoom];
 const aperture=()=>draft.full_map?[0,0,960,540]:[166,109,628,317];
 const point=e=>{
  const b=canvas.getBoundingClientRect();
  return [(e.clientX-b.left)*960/b.width,(e.clientY-b.top)*540/b.height];
 };
 function refresh(){if(!frame)frame=requestAnimationFrame(paint)}
 function paint(){
  frame=0;
  canvas.setAttribute('aria-label','Sample world map, '+Math.round(zoom*100)+'% zoom, '+bends.length+' bends');
  const [w,h]=size(),[l,t,a,b]=aperture();
  cx=Math.min(l+w/2,Math.max(l+a-w/2,cx));cy=Math.min(t+h/2,Math.max(t+b-h/2,cy));
  ctx.fillStyle='#0d171f';ctx.fillRect(0,0,960,540);
  if(!draft.full_map){
   ctx.fillStyle='#030608';ctx.fillRect(90,48,780,439);
   ctx.fillStyle='#ddece9';ctx.font='bold 20px sans-serif';ctx.fillText('Map',90,33);ctx.fillText('Back',90,519);
   ctx.font='14px sans-serif';ctx.fillText('SCROLL   /   ZOOM   /   TARGET   /   LEGEND',513,464);
  }
  ctx.save();ctx.beginPath();ctx.rect(l,t,a,b);ctx.clip();
  ctx.fillStyle=draft.map_water_color;ctx.fillRect(0,0,960,540);
  if(im.naturalWidth){
   ctx.drawImage(im,cx-w/2,cy-h/2,w,h);
   ctx.globalCompositeOperation='multiply';ctx.fillStyle=draft.map_terrain_tint;ctx.fillRect(l,t,a,b);ctx.globalCompositeOperation='source-over';
  }else{ctx.fillStyle='#fff';ctx.font='18px sans-serif';ctx.fillText('Import a world PNG to preview terrain',320,245)}
  const project=([x,y])=>[cx+(x-.5)*w,cy+(y-.5)*h];
  const [px,py]=project(player),[tx,ty]=project(target);
  if(draft.gps){
   const width=draft.route_width;
   if(draft.route_dash)ctx.setLineDash([width*2+5,width+4]);
   ctx.beginPath();ctx.moveTo(px,py);ctx.lineJoin="round";ctx.lineCap="round";
   for(const p of sample().slice(1))ctx.lineTo(...project(p));
   ctx.save();ctx.globalAlpha=draft.route_opacity/100;
   for(const [c,n] of [[draft.route_outline,width+2*draft.route_edge],[draft.route_color,width]].slice(draft.route_edge?0:1)){ctx.strokeStyle=c;ctx.lineWidth=n;ctx.stroke()}
   ctx.restore();ctx.setLineDash([]);
  }
  for(const [x,y,color] of [[px,py,'#fcfffe'],[tx,ty,'#ff7354']]){
   ctx.save();ctx.translate(x,y);
   ctx.beginPath();ctx.arc(0,0,16,0,Math.PI*2);ctx.fillStyle=color+"44";ctx.fill();
   ctx.rotate(Math.PI/4);ctx.fillStyle='#08161e';ctx.fillRect(-9,-9,18,18);ctx.fillStyle=color;ctx.fillRect(-6,-6,12,12);ctx.restore();
  }
  if(draft.map_info){
   const path=draft.gps?sample():[player,target];
   const metres=Math.round(5980*path.slice(1).reduce((sum,p,i)=>sum+Math.hypot(path[i][0]-p[0],path[i][1]-p[1]),0));
   const unit=[10,50,100,200,500,1000].find(n=>n*w/5980>=44)||1000;
   const span=unit*w/5980;
   ctx.fillStyle="#111e27";ctx.fillRect(l+14,t+b-55,span+24,42);
   ctx.fillStyle="#eef6ff";ctx.font="bold 14px monospace";ctx.fillText(unit+" m",l+25,t+b-35);
   ctx.fillStyle=draft.route_color;ctx.fillRect(l+25,t+b-27,span,3);
   ctx.fillStyle='#111e27';ctx.fillRect(l+14,t+14,240,42);
   ctx.fillStyle=draft.route_color;ctx.fillRect(l+14,t+14,3,42);
   ctx.font='bold 17px monospace';ctx.fillText((draft.gps&&demo?'R ':draft.gps&&bends.length?'S ':'D ')+(draft.gps&&metres>=1000?(Math.round(metres/100)/10).toFixed(1)+' km':metres+' m'),l+133,t+41);
   ctx.fillStyle='#eef6ff';ctx.fillText((w/a).toFixed(1)+'×',l+34,t+41);
  }
  if(!draft.hide_driving){
   // Editor sample only, matching the independent radar stroke control.
   ctx.save();ctx.translate(l+a-81,t+80);
   ctx.beginPath();ctx.arc(0,0,64,0,Math.PI*2);
   ctx.fillStyle='#101e2a';ctx.fill();ctx.strokeStyle='#e2ecea';ctx.lineWidth=4;ctx.stroke();ctx.clip();
   const span=1290,stroke=draft.driving_width||draft.route_width;
   if(im.naturalWidth)ctx.drawImage(im,-player[0]*span,-player[1]*span,span,span);
   ctx.beginPath();ctx.moveTo(0,0);
   for(const [u,v] of sample().slice(1))ctx.lineTo((u-player[0])*span,(v-player[1])*span);
   if(draft.route_dash)ctx.setLineDash([10,5]);
   ctx.save();ctx.globalAlpha=draft.route_opacity/100;
   for(const [colour,weight] of [[draft.route_outline,stroke+2*draft.route_edge],[draft.route_color,stroke]].slice(draft.route_edge?0:1)){
    ctx.strokeStyle=colour;ctx.lineWidth=weight;ctx.stroke();
   }
   ctx.restore();ctx.setLineDash([]);ctx.beginPath();ctx.moveTo(0,-11);ctx.lineTo(8,9);ctx.lineTo(0,5);ctx.lineTo(-8,9);ctx.closePath();
   ctx.fillStyle='white';ctx.fill();ctx.lineWidth=2;ctx.strokeStyle='#081521';ctx.stroke();
   ctx.restore();
  }
  ctx.restore();
 }
 function scale(f,x=480,y=270){
  const z=Math.max(1,Math.min(8,zoom*f));
  cx=x+(cx-x)*z/zoom;cy=y+(cy-y)*z/zoom;zoom=z;refresh();
 }
 canvas.tabIndex=0;
 const recenter=()=>{cx=480;cy=270;zoom=1;refresh()};
 canvas.onkeydown=e=>{
  if(e.altKey||e.ctrlKey||e.metaKey||drag)return;
  switch(e.key){
   case 'ArrowLeft':cx+=36;break;
   case 'ArrowRight':cx-=36;break;
   case 'ArrowUp':cy+=36;break;
   case 'ArrowDown':cy-=36;break;
   case '+':case '=':scale(1.25);break;
   case '-':scale(.8);break;
   case 'Home':recenter();break;
   default:return;
  }
  e.preventDefault();e.stopPropagation();refresh();
 };
 canvas.onwheel=e=>{if(!e.deltaY||drag)return;e.preventDefault();scale(e.deltaY<0?1.15:1/1.15,...point(e))};
 canvas.onpointerdown=e=>{
  if(e.button||drag||!e.isPrimary)return;
  const [x,y]=point(e),[l,t,w,h]=aperture();
  if(x<l||x>l+w||y<t||y>t+h)return;
  canvas.setPointerCapture(e.pointerId);drag={id:e.pointerId,x,y,cx,cy,moved:false,via:e.shiftKey};
 };
 canvas.onpointermove=e=>{
  if(!drag||e.pointerId!==drag.id)return;
  const [x,y]=point(e);
  if(Math.hypot(x-drag.x,y-drag.y)>4)drag.moved=true;
  if(drag.moved){cx=drag.cx+x-drag.x;cy=drag.cy+y-drag.y;refresh()}
 };
 canvas.onpointerup=e=>{
  if(!drag||e.pointerId!==drag.id)return;
  canvas.onpointermove(e);
  if(!drag.moved){
   const [w,h]=size(),p=[(drag.x-cx)/w+.5,(drag.y-cy)/h+.5];
   if(demo)bends=[];
   demo=false;
   if(drag.via){if(bends.length<64)bends.push(p)}
   else [target[0],target[1]]=p;
   refresh();
  }
  drag=null;
 };
 canvas.onpointercancel=canvas.onlostpointercapture=e=>{
  if(drag?.id===e.pointerId)drag=null;
 };
 const hint=document.createElement('small');hint.textContent='Preview only · Click target · Shift+click adds a bend · Arrows pan · +/− zoom · Home resets view';
 dialog.querySelector('nav').append(button('−',()=>scale(.8)),button('+',()=>scale(1.25)),button('Recenter',recenter),hint);
 const focus=p=>{
  zoom=3;const [w,h]=size();cx=480-(p[0]-.5)*w;cy=270-(p[1]-.5)*h;refresh();
 };
 dialog.querySelector('nav').insertBefore(button('Player',()=>focus(player)),hint);
 dialog.querySelector('nav').insertBefore(button('Waypoint',()=>focus(target)),hint);
 const street=()=>{
  bends=example.slice(1,-1);demo=true;
  [target[0],target[1]]=example.at(-1);
  focus([.11,.395]);
 };
 dialog.querySelector('nav').insertBefore(button('Street example',street),hint);
 dialog.querySelector('nav').insertBefore(button('Undo bend',()=>{if(bends.length){demo=false;bends.pop();refresh()}}),hint);
 im.onload=refresh;
 const src=style.main_art||window.HUDI_MAP_PREVIEW||window.HUDI_STARTER_MAPS?.watered;
 if(src)im.src=src;
 const changed=new Set();
 for(const [key,name] of [['full_map','Fullscreen · hide frame'],['gps','Pause GPS · road route'],['hide_driving','Hide driving route'],['driving_width','Radar px · 0 inherits'],['map_info','Zoom and distance'],['route_dash','Dashed line'],['map_terrain_tint','Terrain tint'],['map_water_color','Outer water'],['route_color','Route color'],['route_width','Width (px)'],['route_outline','Outline color'],['route_edge','Outline px'],['route_opacity','Route opacity %']]){
  const label=document.createElement('label'),input=document.createElement('input');
  input.type=typeof draft[key]==='boolean'?'checkbox':typeof draft[key]==='number'?'number':'color';
  if(input.type==='number'){input.min=key==='route_width'?1:0;input.max=key==='route_edge'?5:key==='route_opacity'?100:10;input.required=true}
  const prop=input.type==='checkbox'?'checked':'value';input[prop]=draft[key];
  input.oninput=()=>{
   if(!input.validity.valid)return;
   draft[key]=input.type==='number'?input.valueAsNumber:input[prop];changed.add(key);refresh();
  };
  if(key==='route_color')input.dataset.route='1';
  label.append(name,input);controls.append(label);
 }
 const palette=document.createElement('nav');
 palette.setAttribute('aria-label','Route colours');
 for(const [name,color] of [['Lagoon','#72eace'],['Amber','#ffbf55'],['Ice','#51f3ff'],['Rose','#ff87b6']]){
  const swatch=button(name,()=>{
   const input=controls.querySelector('[data-route]');
   input.value=color;input.dispatchEvent(new Event('input'));
  });
  swatch.style.borderLeft='6px solid '+color;palette.append(swatch);
 }
 const status=document.createElement('small');
 status.setAttribute('role','status');
 function routeStatus(){
  const hidden=draft.hide_driving||!draft.route_opacity;
  status.textContent=(hidden?'Driving line hidden':'Stock radar · '+(draft.driving_width||draft.route_width)+' px')+
   (draft.route_opacity?'':' · opacity is zero')+' · Preview assumes DrivingGPS=2. Mode 1 follows pause GPS. Mode 0 disables radar routing.';
 }
 controls.addEventListener('input',routeStatus);routeStatus();
 controls.after(palette,status);
 dialog.querySelector('footer').append(button('Cancel' ,()=>dialog.close()),button('Apply map settings',()=>{
  for(const input of controls.querySelectorAll('input'))if(!input.reportValidity())return;
  remember();for(const key of changed)style[key]=draft[key];
  if(changed.size)q().style=style;
  q().map_widget={...(q().map_widget||{x:7,y:15,w:86,h:69}),enabled:true};dialog.close();render();
 }));
 document.body.append(dialog);dialog.onclose=()=>{im.onload=null;cancelAnimationFrame(frame);dialog.remove()};dialog.showModal();street();
}

// Names follow the native CRadar IDs. These are authoring groups, never
// instructions to reveal an entity or change its native discovery state.
const radarNames='None|White marker|Centre|You are here|North|Airyard|Ammu-Nation|Barber|Big Smoke|Boatyard|Burger Shot|Bulldozer|Catalina|Cesar|Cluckin’ Bell|CJ|C.R.A.S.H.|Diner|Emmet|Enemy attack|Fire|Girlfriend|Hospital|Syndicate|Madd Dogg|Mafia casino|MC Strap|Mod garage|OG Loc|Pizza|Police|Property for sale|Property unavailable|Race|Ryder|Save|School|Unknown|Sweet|Tattoo|The Truth|Waypoint|Toreno ranch|Triads|Triads casino|Clothing|Woozie|Zero|Disco|Bar|Restaurant|Truck|Cash|Flag|Gym|Impound|Light|Runway|Blue gang|Purple gang|Yellow gang|Neutral gang|Green gang|Pay ’n’ Spray'.split('|');
function markerFilters(style){
 const groups={'Navigation':[1,2,3,4,35,37,41,53,56,57],'Food & leisure':[10,14,17,29,48,49,50,54],'Shops & services':[6,7,18,20,22,27,30,39,45,55,63],'Travel & activities':[5,9,11,33,36,51],'Property & cash':[31,32,52],'Gangs':[19,58,59,60,61,62]};
 const all=radarNames.map((_,i)=>i).slice(1);
 groups['Contacts & missions']=all.filter(i=>!Object.values(groups).some(g=>g.includes(i)));
 const keys=['map_radar_hidden','map_legend_hidden'];
 const draft=keys.map(k=>new Set(style[k]||[]));
 const dialog=document.createElement('dialog');dialog.id='marker-filters';
 dialog.innerHTML='<header><strong>Map and legend filters</strong><small>Applies to page 05 only. GTA still controls discovery.</small></header><nav><input type="search" placeholder="Search names or IDs" aria-label="Find marker"><select aria-label="Category"></select><select aria-label="Sort markers"><option>By ID</option><option>By name</option></select></nav><div class="filter-head"><span>Visible in</span></div><section></section><footer><small></small></footer>';
 const [category,order]=dialog.querySelectorAll('select'),search=dialog.querySelector('input'),body=dialog.querySelector('section'),foot=dialog.querySelector('footer');
 category.add(new Option('All categories',''));for(const k of Object.keys(groups))category.add(new Option(k,k));
 const bulk=['Map','Legend'].map((name,i)=>{
  const box=document.createElement('input'),label=document.createElement('label');box.type='checkbox';box.setAttribute('aria-label',name+' results');
  label.append(box,name);dialog.querySelector('.filter-head').append(label);
  box.onchange=()=>{for(const id of matches)box.checked?draft[i].delete(id):draft[i].add(id);paint()};return box;
 });
 let matches=[];
 function update(){
  bulk.forEach((box,i)=>{
   const n=matches.filter(id=>!draft[i].has(id)).length;
   box.disabled=!matches.length;box.checked=n>0&&n===matches.length;box.indeterminate=n>0&&n<matches.length;
  });
  foot.querySelector('small').textContent=matches.length+' results · Hidden on map '+draft[0].size+' · Hidden in legend '+draft[1].size;
 }
 function paint(){
  const q=search.value.toLowerCase().trim();
  matches=(groups[category.value]||all).filter(i=>(i+' '+radarNames[i]).toLowerCase().includes(q));
  if(order.selectedIndex)matches.sort((a,b)=>radarNames[a].localeCompare(radarNames[b]));
  body.replaceChildren();
  for(const id of matches){
   const row=document.createElement('div'),name=document.createElement('span');
   name.textContent=String(id).padStart(2,'0')+'   '+radarNames[id];row.append(name);
   draft.forEach((set,i)=>{
    const check=document.createElement('input');check.type='checkbox';check.checked=!set.has(id);
    check.setAttribute('aria-label',(i?'Legend':'Map')+' '+radarNames[id]);
    check.onchange=()=>{check.checked?set.delete(id):set.add(id);update()};row.append(check);
   });body.append(row);
  }
  if(!matches.length)body.textContent='No markers match this search.';
  update();
 }
 search.oninput=category.onchange=order.onchange=paint;
 const compact=document.createElement('input'),label=document.createElement('label');
 compact.type='checkbox';compact.checked=!!style.compact_legend;
 label.append(compact,'Close legend gaps');foot.append(label);
 foot.append(button('Restore all',()=>{draft.forEach(s=>s.clear());paint()}),button('Cancel',()=>dialog.close()),button('Apply filters',()=>{
  remember();if(compact.checked)style.compact_legend=true;else delete style.compact_legend;keys.forEach((k,i)=>{if(draft[i].size)style[k]=[...draft[i]].sort((a,b)=>a-b);else delete style[k]});
  dialog.close();render();
 }));
 dialog.onclose=()=>dialog.remove();document.body.append(dialog);paint();dialog.showModal();search.focus();
}
