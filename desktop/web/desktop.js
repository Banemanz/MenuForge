'use strict';
const session=location.pathname.split('/')[1];
let operation=null,working=false,locations={};fetch("api/location").then(r=>r.json()).then(r=>locations=r).catch(()=>{});
function state(text){$('status').textContent=text;}
async function api(name,body){let r=await fetch('api/'+name,{method:'POST',headers:{'Content-Type':'application/json','X-Hudimizer':session},body:JSON.stringify(body)});if(!r.ok)throw Error(await r.text());return r.json()}
function dialog(mode){if(working)return;operation=mode;const exportMode=mode==='export';const titles={vanilla:'Import vanilla GTA SA',workspace:'Open Hudimizer workspace',asset:'Import reference assets',export:'Export workspace'};const help={vanilla:'Choose your GTA installation folder or gta_sa.exe. Reads original menu data, TXDs and GXT; no original files are changed.',workspace:'Choose an existing hudimizer folder (or its parent). Reopens editable theme and reference assets.',asset:'Choose an individual TXD or GXT file.',export:'Choose an existing directory OUTSIDE GTA. A complete new hudimizer folder is created; existing files are never overwritten.'};$('dialog-title').textContent=titles[mode];$('dialog-help').textContent=help[mode];$('path-value').value=locations[mode]||'';$('resolution-label').hidden=!exportMode;$('path-dialog').showModal();$('path-value').focus()}
$('import-game').onclick=()=>dialog('vanilla');$('import-workspace').onclick=()=>dialog('workspace');$('import-assets').onclick=()=>dialog('asset');$('export-workspace').onclick=()=>dialog('export');$('path-cancel').onclick=()=>$('path-dialog').close();
$('path-confirm').onclick=async()=>{const path=$('path-value').value.trim();if(!path)return;const mode=operation;$('path-dialog').close();working=true;try{if(mode!=='export'){state('Reading original files…');let r=await api('import',{Path:path,Kind:mode});if(r.new_game_import||r.workspace){remember();theme=r.theme;setSavePath(r.workspace?r.target:'');render()}else if(r.text){remember();for(const p of pages){const v=theme.pages[p.page_id];if(r.text[p.title_gxt_key]?.decoded)v.title=r.text[p.title_gxt_key].label;for(const e of p.entries){if(v.entries[e.slot]&&r.text[e.gxt_key]?.decoded)v.entries[e.slot].label=r.text[e.gxt_key].label}}render()}const lib=$('asset-library');lib.replaceChildren();window.HUDI_MAP_PREVIEW=undefined;for(const asset of r.assets||[]){const b=document.createElement('button');const im=document.createElement('img');im.src='api/asset/'+asset.id;if(asset.name.toLowerCase()==='map'&&/fronten2\.txd$/i.test(asset.source))window.HUDI_MAP_PREVIEW=im.src;im.alt=asset.name;b.append(im,document.createTextNode(asset.name));b.title=asset.source+' • '+asset.format+' • '+asset.width+'×'+asset.height+' • click to apply to selected texture target';b.onclick=async()=>{try{const blob=await fetch(im.src).then(x=>{if(!x.ok)throw Error('Asset unavailable');return x.blob()});const data=await new Promise((resolve,reject)=>{const f=new FileReader();f.onload=()=>resolve(f.result);f.onerror=reject;f.readAsDataURL(blob)});remember();const target=$('asset-target').value;if(target==='background')q().image=data;else if(target==='label_image'||target==='value_image'){if(!e())throw Error('Select a menu element first.');e().style=e().style||{};e().style[target]=data}else{q().style=q().style||{};q().style[target]=data}render();state('Reference texture applied to '+target.replaceAll('_',' ')+'.')}catch(e){state(String(e))}};lib.append(b)}render();state((r.verified?'Hoodlum table verified. ':'')+(r.assets||[]).length+' reference textures. '+(r.warnings||[]).join(' | '));}else{if(!valid(theme))throw Error('Invalid theme');const [Width,Height]=$('resolution').value.split('x').map(Number);state('Compiling all 44 pages into a new workspace…');let r=await api('export',{Parent:path,Theme:theme,Width,Height});setSavePath(r.path);state('Exported '+r.pages+' pages to '+r.path+' — INSTALL.txt included. '+(r.warning||''));showInstall(r.path);}}catch(e){state(String(e))}finally{working=false}};
$('quit').onclick=async()=>{if(working)return;if(!confirm('Exit Hudimizer? Export or save your edits first.'))return;try{await api('quit',{});window.close()}catch(e){state(String(e))}};

function showInstall(path){const d=document.createElement('dialog');const h=document.createElement('h2');h.textContent='Export complete — install your theme';const p=document.createElement('p');p.textContent=path;const instructions=document.createElement('p');instructions.textContent='Close GTA and the editor. Back up the existing hudimizer folder in the GTA directory. Copy this entire exported hudimizer folder beside gta_sa.exe and the matching Hudimizer.asi. Do not merge individual files or create a nested hudimizer folder. Start GTA; F9 compares vanilla and custom.';const b=document.createElement('button');b.textContent='Open export location';b.onclick=async()=>{try{await api('reveal-export',{})}catch(e){state(String(e))}};const close=document.createElement('button');close.textContent='Done';close.onclick=()=>d.close();d.append(h,p,instructions,b,close);document.body.append(d);d.onclose=()=>d.remove();d.showModal()}

let savePath='';
function setSavePath(path){
 savePath=path||'';
 if(savePath)locations.workspace=savePath;
 const b=$('save-workspace');
 b.disabled=!savePath;
 b.title=savePath?'Save to '+savePath+' (Ctrl+S)':'Open or export a workspace first'
}
setSavePath('');
$('save-workspace').onclick=async()=>{
 if(working||!savePath)return;
 if(!valid(theme)){state('Invalid theme');return}
 if(!confirm('Replace all generated pages in '+savePath+' at the workspace resolution? Close GTA first. Previous generated files will be kept in a sibling backup folder.'))return;
 working=true;$('save-workspace').disabled=true;
 state('Building and verifying 44 pages…');
 try{
  const submitted=JSON.stringify(theme);
  const r=await api('save',{Theme:theme,Expected:savePath});
  state((JSON.stringify(theme)===submitted?'Saved. ':'Saved earlier snapshot; newer edits are not saved. ')+ 'Previous files in '+r.backup);
 }catch(e){state(String(e))}
 finally{working=false;setSavePath(savePath)}
};
window.addEventListener('keydown',e=>{
 if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==='s'){
  e.preventDefault();
  if(document.querySelector('dialog[open]'))return;
  if(savePath)$('save-workspace').click();else if(!working)dialog('export')
 }
});
