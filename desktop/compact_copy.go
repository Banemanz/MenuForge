package main

import (
 "encoding/json"
 "errors"
 "fmt"
 "io"
 "io/fs"
 "os"
 "path/filepath"
 "strings"
)

// Offline migration: never write into the source or game directory. Copy only
// generated workspace components, not browser downloads, old binaries or logs.
func compactCopy(source,parent string)(string,error){
 source,e:=filepath.Abs(source);if e!=nil{return "",e};source,e=filepath.EvalSymlinks(source);if e!=nil{return "",e}
 parent,e=filepath.Abs(parent);if e!=nil{return "",e};parent,e=filepath.EvalSymlinks(parent);if e!=nil{return "",e}
 if under(parent,source)||under(source,parent)&&filepath.Clean(filepath.Join(parent,"menuforge"))==source{return "",errors.New("choose a separate output directory")}
 for d:=parent;;d=filepath.Dir(d){if _,e=os.Stat(filepath.Join(d,"gta_sa.exe"));e==nil{return "",errors.New("choose output outside the GTA installation")};if filepath.Dir(d)==d{break}}
 final:=filepath.Join(parent,"menuforge");if _,e=os.Lstat(final);!os.IsNotExist(e){return "",errors.New("destination menuforge already exists")}
 if _,e=reopenWorkspace(source);e!=nil{return "",fmt.Errorf("verify source: %w",e)};if _,e=reopenReferences(source);e!=nil{return "",e}
 stage,e:=os.MkdirTemp(parent,".menuforge-compact-");if e!=nil{return "",e};defer os.RemoveAll(stage)
 copyTree:=func(name string)error{
  src:=filepath.Join(source,name);if _,e:=os.Lstat(src);os.IsNotExist(e){return nil}else if e!=nil{return e}
  return filepath.WalkDir(src,func(path string,d fs.DirEntry,e error)error{
   if e!=nil{return e};rel,e:=filepath.Rel(source,path);if e!=nil{return e};dst:=filepath.Join(stage,rel)
   if d.IsDir(){return os.MkdirAll(dst,0755)};info,e:=d.Info();if e!=nil{return e};if !info.Mode().IsRegular()||info.Size()>128<<20{return errors.New("unsupported workspace component: "+rel)}
   r,e:=os.Open(path);if e!=nil{return e};defer r.Close();w,e:=os.OpenFile(dst,os.O_CREATE|os.O_EXCL|os.O_WRONLY,0644);if e!=nil{return e};n,e:=io.Copy(w,io.LimitReader(r,info.Size()+1));ce:=w.Close();if e!=nil{return e};if ce!=nil{return ce};if n!=info.Size(){return errors.New("source changed while copying")};return nil
  })
 }
 names:=[]string{"theme.json","manifest.json","menu_table.bin","index.html","cursor.txd","cursor.hcr","reference"};for _,p:=range native.Pages{names=append(names,fmt.Sprintf("%02d",p.ID))};for _,n:=range names{if e=copyTree(n);e!=nil{return "",e}}
 // Keep every user INI setting. Rename only the legacy section header.
 ini:=[]byte(defaultINI);entries,e:=os.ReadDir(source);if e!=nil{return "",e}
 for _,want:=range []string{"menuforge.ini","hudimizer.ini"}{found:=false;for _,f:=range entries{if strings.EqualFold(f.Name(),want){if !f.Type().IsRegular(){return "",errors.New("unsupported INI")};ini,e=boundedFile(filepath.Join(source,f.Name()),1<<20);if e!=nil{return "",e};found=true;break}};if found{break}}
 lines:=strings.Split(string(ini),"\n");for i,line:=range lines{if strings.EqualFold(strings.TrimPrefix(strings.TrimSpace(line),"\ufeff"),"[Hudimizer]"){lines[i]=strings.Replace(line,strings.TrimPrefix(strings.TrimSpace(line),"\ufeff"),"[MenuForge]",1)}}
 if e=write(filepath.Join(stage,"menuforge.ini"),[]byte(strings.Join(lines,"\n")));e!=nil{return "",e}
 if e=write(filepath.Join(stage,"INSTALL.txt"),[]byte(workspaceInstall));e!=nil{return "",e};if e=exportAIGuides(stage);e!=nil{return "",e}
 b,e:=boundedFile(filepath.Join(stage,"manifest.json"),1<<20);if e!=nil{return "",e};var manifest map[string]any;if e=json.Unmarshal(b,&manifest);e!=nil{return "",e}
 sums,e:=compactGenerated(stage);if e!=nil{return "",e};manifest["asset_storage"]="MFC1-or-raw";manifest["asset_sha256"]=sums
 if e=writeJSON(filepath.Join(stage,"manifest.json"),manifest);e!=nil{return "",e};if _,e=reopenWorkspace(stage);e!=nil{return "",e};if _,e=reopenReferences(stage);e!=nil{return "",e}
 if _,e=os.Lstat(final);!os.IsNotExist(e){return "",errors.New("destination appeared during migration")};if e=os.Rename(stage,final);e!=nil{return "",e};return final,nil
}
