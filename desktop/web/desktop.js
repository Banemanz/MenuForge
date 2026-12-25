'use strict';
const session=location.pathname.split('/')[1];
let operation=null,working=false,locations={};fetch("api/location").then(r=>r.json()).then(r=>locations=r).catch(()=>{});
function state(text){$('status').textContent=text;}
async function api(name,body){let r=await fetch('api/'+name,{method:'POST',headers:{'Content-Type':'application/json','X-MenuForge':session},body:JSON.stringify(body)});if(!r.ok)throw Error(await r.text());return r.json()}
function dialog(mode){if(working)return;operation=mode;const exportMode=mode==='export';const titles={vanilla:'Import vanilla GTA SA',workspace:'Open MenuForge workspace',asset:'Import reference assets',export:'Export workspace'};const help={vanilla:'Choose your GTA installation folder or gta_sa.exe. Reads original menu data, TXDs and GXT; no original files are changed.',workspace:'Choose an existing menuforge folder (or its parent). Reopens editable theme and reference assets.',asset:'Choose an individual TXD or GXT file.',export:'Choose an existing directory OUTSIDE GTA. A complete new menuforge folder is created; existing files are never overwritten.'};$('dialog-title').textContent=titles[mode];$('dialog-help').textContent=help[mode];$('path-value').value=locations[mode]||'';$('language-label').hidden=mode!=='vanilla';$('resolution-label').hidden=!exportMode;$('path-dialog').showModal();$('path-value').focus()}
$('import-game').onclick=()=>dialog('vanilla');$('import-workspace').onclick=()=>dialog('workspace');$('import-assets').onclick=()=>dialog('asset');$('export-workspace').onclick=()=>dialog('export');$('path-cancel').onclick=()=>$('path-dialog').close();
$('path-confirm').onclick=async()=>{const path=$('path-value').value.trim();if(!path)return;const mode=operation;$('path-dialog').close();beginJob(mode);try{if(mode!=='export'){state('Reading original files…');let r=await api('import',{Path:path,Kind:mode,Language:mode==="vanilla"?$("stock-language").value:""});if(r.new_game_import||r.workspace){history=[];future=[];theme=r.theme;setSavePath(r.workspace?r.target:'');render()}else if(r.text){remember();for(const p of pages){const v=theme.pages[p.page_id];if(r.text[p.title_gxt_key]?.decoded)v.title=r.text[p.title_gxt_key].label;for(const e of p.entries){if(v.entries[e.slot]&&r.text[e.gxt_key]?.decoded)v.entries[e.slot].label=r.text[e.gxt_key].label}}render()}const lib=$('asset-library');lib.replaceChildren();window.HUDI_MAP_PREVIEW=undefined;for(const asset of r.assets||[]){const b=document.createElement('button');const im=document.createElement('img');im.src='api/asset/'+asset.id;if(asset.name.toLowerCase()==='map'&&/fronten2\.txd$/i.test(asset.source))window.HUDI_MAP_PREVIEW=im.src;im.alt=asset.name;b.append(im,document.createTextNode(asset.name));b.title=asset.source+' • '+asset.format+' • '+asset.width+'×'+asset.height+' • click to apply to selected texture target';b.onclick=async()=>{try{
 const page=pid,original=theme,target=$('asset-target').value,selected=slot;
 if((target==='main_art'||target==='radar')&&page!==5)throw Error('Select page 05 first.');
 if((target==='main_art'||target==='radar')&&(asset.width!==asset.height||asset.width>(target==='radar'?256:2048)))throw Error('Choose a square texture up to '+(target==='radar'?256:2048)+' px.');
 const blob=await fetch(im.src).then(x=>{if(!x.ok)throw Error('Asset unavailable');return x.blob()});const data=await new Promise((resolve,reject)=>{const f=new FileReader();f.onload=()=>resolve(f.result);f.onerror=reject;f.readAsDataURL(blob)});if(page!==pid||theme!==original||selected!==slot)return;
 if(target==='radar'||target==='main_art'){
  const id=target==='radar'?prompt('Native radar sprite ID (1–63)','41'):'';
  if(id===null)return;
  if(target==='radar'&&!/^([1-9]|[1-5][0-9]|6[0-3])$/.test(id))throw Error('Invalid radar ID');
  remember();const s=q().style??={};
  q().map_widget={...(q().map_widget||{x:7,y:15,w:86,h:69}),enabled:true};
  if(target==='radar'){
   (s.map_radar_icons??={})[id]??={scale:100,opacity:100,tint:'#ffffff'};
   (s.map_radar_art??={})[id]=data;
  }else s.main_art=data;
  selectedWidget='map_widget';render();state('Applied '+asset.name+' to the Map page.');return;
 }
 if((target==='label_image'||target==='value_image')&&!e())throw Error('Select a menu element first.');
 remember();if(target==='background')q().image=data;else if(target==='label_image'||target==='value_image'){if(!e())throw Error('Select a menu element first.');e().style=e().style||{};e().style[target]=data}else{q().style=q().style||{};q().style[target]=data}render();state('Reference texture applied to '+target.replaceAll('_',' ')+'.')}catch(e){state(String(e))}};lib.append(b)}$('texture-filter').value='';filterTextures();render();state((r.summary?r.summary+' · ':'')+(r.verified?'Hoodlum table verified. ':'')+(r.assets||[]).length+' reference textures. '+(r.warnings||[]).join(' | '));}else{if(!valid(theme))throw Error('Invalid theme');const [Width,Height]=$('resolution').value.split('x').map(Number);state('Compiling all 44 pages into a new workspace…');let r=await api('export',{Parent:path,Theme:theme,Width,Height});setSavePath(r.path);state('Exported '+r.pages+' pages to '+r.path+' — INSTALL.txt included. '+(r.warning||''));showInstall(r.path);}}catch(e){state(String(e))}finally{endJob()}};
$('quit').onclick=async()=>{if(working)return;if(!confirm('Exit MenuForge? Export or save your edits first.'))return;try{await api('quit',{});window.close()}catch(e){state(String(e))}};

function showInstall(path){const d=document.createElement('dialog');const h=document.createElement('h2');h.textContent='Export complete — install your theme';const p=document.createElement('p');p.textContent=path;const instructions=document.createElement('p');instructions.textContent='Close GTA and the editor. Back up the existing menuforge folder in the GTA directory. Copy this entire exported menuforge folder beside gta_sa.exe and the matching MenuForge.asi. Do not merge individual files or create a nested menuforge folder. Start GTA; F9 compares vanilla and custom.';const b=document.createElement('button');b.textContent='Open export location';b.onclick=async()=>{try{await api('reveal-export',{})}catch(e){state(String(e))}};const close=document.createElement('button');close.textContent='Done';close.onclick=()=>d.close();d.append(h,p,instructions,b,close);document.body.append(d);d.onclose=()=>d.remove();d.showModal()}

let savePath='';
function setSavePath(path){
 savePath=path||'';
 if(savePath)locations.workspace=savePath;
 const b=$('save-workspace');
 b.disabled=working||!savePath;
 b.title=savePath?'Save to '+savePath+' (Ctrl+S)':'Open or export a workspace first'
}
setSavePath('');
$('save-workspace').onclick=async()=>{
 if(working||!savePath)return;
 if(!valid(theme)){state('Invalid theme');return}
 if(!confirm('Replace all generated pages in '+savePath+' at the workspace resolution? Close GTA first. Previous generated files will be kept in a sibling backup folder.'))return;
 beginJob('save');
 state('Building and verifying 44 pages…');
 try{
  const submitted=JSON.stringify(theme);
  const r=await api('save',{Theme:theme,Expected:savePath});
  state((JSON.stringify(theme)===submitted?'Saved. ':'Saved earlier snapshot; newer edits are not saved. ')+ 'Previous files in '+r.backup);
 }catch(e){state(String(e))}
 finally{endJob()}
};
window.addEventListener('keydown',e=>{
 if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==='s'){
  e.preventDefault();
  if(document.querySelector('dialog[open]'))return;
  if(savePath)$('save-workspace').click();else if(!working)dialog('export')
 }
});

// Poll only while a compile is in flight. Each completed page is reported
// after its optional artwork has been written, before the final verification.
let jobTimer,jobId=0;
function beginJob(mode){
 working=true;
 const id=++jobId,start=performance.now(),job=$('job'),bar=job.querySelector('progress'),detail=job.querySelector('small');
 const compile=mode==='save'||mode==='export';
 job.querySelector('strong').textContent=mode==='save'?'Saving workspace':compile?'Exporting workspace':'Opening files';
 bar.removeAttribute('value');detail.textContent=compile?'Preparing renderer…':'Reading and checking files…';
 job.hidden=false;document.body.setAttribute('aria-busy','true');
 for(const key of ['save-workspace','export-workspace','import-workspace','import-game','import-assets','quit'])$(key).disabled=true;
 let polling=false;
 function refresh(){
  job.querySelector('span').textContent=Math.floor((performance.now()-start)/1000)+' s';
  if(!compile||polling)return;
  polling=true;
  fetch('api/progress',{cache:'no-store'}).then(r=>r.json()).then(r=>{
   if(id!==jobId||!r.active)return;
   bar.max=r.total;bar.value=r.completed;
   detail.textContent=r.completed===r.total?'All pages built · finalizing workspace…':r.completed+' / '+r.total+' pages built';
  }).catch(()=>{}).finally(()=>polling=false);
 }
 job.querySelector('span').textContent='0 s';jobTimer=setInterval(refresh,600);
}
function endJob(){
 working=false;jobId++;clearInterval(jobTimer);$('job').hidden=true;document.body.removeAttribute('aria-busy');
 for(const key of ['export-workspace','import-workspace','import-game','import-assets','quit'])$(key).disabled=false;
 setSavePath(savePath);
}

{
 const stage=$('stage'),menu=$('actions');
 let paint=null,previous;
 stage.tabIndex=0;stage.setAttribute('aria-label','Menu canvas');
 function closeMenu(restore=false){
  if(menu.hidden)return;
  menu.hidden=true;menu.replaceChildren();
  if(restore)(previous?.isConnected?previous:stage).focus({preventScroll:true});
 }
 function revealInspector(){
  if(document.body.classList.contains('focus-canvas'))$('focus-canvas').click();
 }
 function layerCommand(name){
  const b=[...$('art-tools').querySelectorAll('button')].find(x=>x.textContent===name);
  if(b)b.click();
 }
 function showActions(ev){
  ev.preventDefault();
  closeMenu();previous=document.activeElement;
  const keyboard=ev.type==='keydown',bounds=stage.getBoundingClientRect();
  const x=keyboard?bounds.left+24:ev.clientX,y=keyboard?bounds.top+24:ev.clientY;
  const currentPage=pid,currentTheme=theme;
  const title=document.createElement('strong');menu.append(title);
  function item(name,run,disabled=false,hint=''){
   const b=button(name,()=>{
    closeMenu(true);
    if(pid===currentPage&&theme===currentTheme)run();
   });
   b.disabled=disabled;b.setAttribute('role','menuitem');
   if(hint){const k=document.createElement('kbd');k.textContent=hint;b.append(k)}
   menu.append(b);return b
  }
  const section=()=>menu.append(document.createElement('hr'));
  const entry=ev.target.closest('.entry'),widget=ev.target.closest('[data-widget]');
  const layers=(sharedMode?theme.shared_layers:q().layers)||[];
  let idx=-1;
  if(artPanel.open&&!widget){
   if(keyboard||ev.target.closest('.art-box'))idx=artIndex;
   else for(const el of stage.querySelectorAll('.art')){
    if(el.dataset.scope!==(sharedMode?'shared':'page'))continue;
    const r=el.getBoundingClientRect();
    if(x>=r.left&&x<=r.right&&y>=r.top&&y<=r.bottom)idx=Number(el.dataset.layer);
   }
  }
  const layer=layers[idx];
  if(layer){
   artIndex=idx;render();
   title.textContent=layer.name||layer.kind;
   item('Edit layer',()=>revealInspector()||$('art-tools').scrollIntoView({block:'nearest'}));
   item('Copy layer',()=>layerCommand('Copy layer'));
   item('Duplicate',()=>layerCommand('Duplicate'),layers.length>=64,'Ctrl+D');
   item('Bring forward',()=>layerCommand('Forward'),idx===layers.length-1);
   item('Send backward',()=>layerCommand('Back'),idx===0);
   item(layer.locked?'Unlock position':'Lock position',()=>{remember();layer.locked=!layer.locked;render()});
   if(layer.animation)item('Edit keyframes',()=>editMotionKeys(layer.animation));
   section();item('Delete layer',()=>layerCommand('Delete'),!!layer.locked).className='danger';
  }else if(widget||(keyboard&&selectedWidget)){
   const key=widget?.dataset.widget||selectedWidget;
   selectedWidget=key;artPanel.open=false;render();
   title.textContent=widgetSpecs().find(w=>w.key===key)?.name||'Widget';
   item('Edit widget',()=>revealInspector()||$('widget-inspector').scrollIntoView({block:'nearest'}));
   if(key==='map_widget')item('Configure map and preview',()=>configureMap());
   if(key==='pause_map_widget')item('Copy map widget',()=>{previewWidgetClip=clone({widget:q()[key],effects:q().map_effects});renderElements()});
  }else if(entry||(keyboard&&e())){
   slot=Number(entry?.dataset.slot??slot);selectedWidget='';artPanel.open=false;render();
   const v=e();title.textContent='Slot '+slot+' · '+v.label;
   item('Edit button',()=>{revealInspector();$('props').scrollIntoView({block:'nearest'});$('props').querySelector('input')?.focus()});
   item('Copy colors and size',()=>{paint={color:v.color,fill:v.fill,size:v.size,opacity:v.opacity};state('Copied button appearance.')});
   item('Paste colors and size',()=>{remember();Object.assign(v,paint);render()},!paint);
   item('Center horizontally',()=>{remember();v.x=(100-v.w)/2;render()});
   item('Show native identity',()=>revealInspector()||$('native').scrollIntoView({block:'nearest'}));
  }else{
   title.textContent='Page '+String(pid).padStart(2,'0');
   item('Add element',()=>$('add-element').click());
   item(artPanel.open?'Finish layers':'Edit layers',()=>$('edit-art').click());
  }
  if(artClip)item('Paste layer',()=>{artPanel.open=true;layerTools();layerCommand('Paste layer')});
  section();
  item('Undo',()=>$('undo').click(),!history.length,'Ctrl+Z');
  item('Redo',()=>$('redo').click(),!future.length,'Ctrl+Y');
  menu.hidden=false;menu.style.left='0';menu.style.top='0';
  menu.style.left=Math.max(4,Math.min(x,innerWidth-menu.offsetWidth-5))+'px';
  menu.style.top=Math.max(4,Math.min(y,innerHeight-menu.offsetHeight-5))+'px';
  menu.querySelector('button:enabled')?.focus({preventScroll:true});
 }
 stage.addEventListener('contextmenu',showActions);
 stage.addEventListener('keydown',ev=>{
  if(ev.key==='ContextMenu'||(ev.key==='F10'&&ev.shiftKey))showActions(ev);
 });
 document.addEventListener('keydown',ev=>{
  if(document.querySelector('dialog[open]')||/INPUT|TEXTAREA|SELECT/.test(ev.target.tagName))return;
  if(menu.hidden){
   if(artPanel.open&&(ev.ctrlKey||ev.metaKey)&&ev.key.toLowerCase()==='d'){ev.preventDefault();layerCommand('Duplicate')}
   return;
  }
  const list=[...menu.querySelectorAll('button:enabled')],i=list.indexOf(document.activeElement);
  const next={ArrowDown:(i+1)%list.length,ArrowUp:(i+list.length-1)%list.length,Home:0,End:list.length-1}[ev.key];
  if(next!==undefined){ev.preventDefault();list[next]?.focus()}
  else if(ev.key==='Escape'||ev.key==='Tab'){ev.preventDefault();closeMenu(true)}
  else if(ev.ctrlKey||ev.metaKey)closeMenu();
 },true);
 document.addEventListener('pointerdown',ev=>{if(!menu.contains(ev.target))closeMenu()},true);
 window.addEventListener('blur',()=>closeMenu());
 window.addEventListener('resize',()=>closeMenu());
}

{
 const dlg=$('command-dialog'),input=$('command-input'),list=$('command-list');
 const focus=$('focus-canvas');
 focus.onclick=()=>{
  const active=document.body.classList.toggle('focus-canvas');
  focus.setAttribute('aria-pressed',String(active));focus.textContent=active?'Show panels':'Focus canvas';
 };
 let matches=[],index=0;
 function highlight(next){
  if(!matches.length)return;
  index=(next+matches.length)%matches.length;
  [...list.children].forEach((b,i)=>b.setAttribute('aria-selected',String(i===index)));
  const active=list.children[index];
  input.setAttribute('aria-activedescendant',active.id);
  active.scrollIntoView({block:'nearest'});
 }
 function refresh(){
  const needle=input.value.toLowerCase().trim().replaceAll('_',' ');
  const actions=['add-element','edit-art','focus-canvas','apply-preset','import-workspace','save-workspace','export-workspace','undo','redo'];
  const items=actions.filter(id=>!$(id).disabled).map(id=>[$(id).textContent,()=>$(id).click()]);
  for(const p of pages){
   const id=p.page_id;
   items.push([String(id).padStart(2,'0')+'   '+p.symbol.replace('SCREEN_','').replaceAll('_',' ')+'   ·   '+theme.pages[id].title,()=>{
    $('find-page').value='';setPage(id);
    $('pages').children[id]?.scrollIntoView({block:'nearest'});
   }]);
  }
  // Expose immutable native identities without running any game action.
  if(needle)for(const page of pages){
   for(const entry of page.entries){
    const {action_id,slot:s,gxt_key,target_page}=entry,id=page.page_id;
    const visual=theme.pages[id].entries[s];
    if(!action_id||!visual)continue;
    const label=String(id).padStart(2,'0')+' / Slot '+s+'   ·   '+visual.label+'   ·   '+gxt_key+'   ·   Action '+action_id+'   ·   Target '+target_page;
    items.push([label,()=>{
     $('find-page').value='';setPage(id);slot=s;render();
     $('pages').children[id]?.scrollIntoView({block:'nearest'});
    }]);
   }
  }
  matches=items.filter(([label])=>label.toLowerCase().replaceAll('_',' ').includes(needle));
  list.replaceChildren();input.removeAttribute('aria-activedescendant');
  matches.forEach(([label,run],i)=>{
   const b=button(label,()=>{dlg.close();run()});
   b.id='cmd-'+i;b.setAttribute('role','option');b.tabIndex=-1;list.append(b);
  });
  if(!matches.length)list.textContent='No matching pages or actions';
  highlight(0);
 }
 input.oninput=refresh;
 input.onkeydown=ev=>{
  if(ev.key==='ArrowDown'||ev.key==='ArrowUp'){ev.preventDefault();highlight(index+(ev.key==='ArrowDown'?1:-1))}
  if(ev.key==='Enter'){ev.preventDefault();list.children[index]?.click()}
 };
 $('commands').onclick=()=>{input.value='';dlg.showModal();refresh();input.focus()};
 dlg.onclick=ev=>{if(ev.target===dlg)dlg.close()};
 window.addEventListener('keydown',ev=>{
  if(document.querySelector('dialog[open]'))return;
  if((ev.ctrlKey||ev.metaKey)&&ev.key.toLowerCase()==='k'){ev.preventDefault();$('commands').click()}
  if(ev.key==='Escape'&&!ev.defaultPrevented&&document.body.classList.contains('focus-canvas'))focus.click();
 });
}

function filterTextures(){
 const query=$('texture-filter').value.trim().toLowerCase();
 const assets=$('asset-library').querySelectorAll('button');
 let count=0;
 for(const b of assets){
  b.hidden=!(b.title+' '+b.textContent).toLowerCase().includes(query);
  if(!b.hidden)count++;
 }
 $('texture-count').textContent=count+' of '+assets.length+' textures';
}
$('texture-filter').oninput=filterTextures;
