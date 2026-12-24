package main

import (
 "bytes"
 "context"
 "encoding/base64"
 "image"
 "image/color"
 "image/png"
 "os"
 "path/filepath"
 "strings"
 "testing"
 "time"
)

func mapCropFixture(t *testing.T) Theme {
 t.Helper()
 theme := referenceTheme()
 v := theme.Pages["41"]
 im := image.NewRGBA(image.Rect(0,0,64,64))
 for y:=0;y<64;y++ { for x:=0;x<64;x++ { im.Set(x,y,color.RGBA{uint8(x*4),uint8(y*4),90,255}) } }
 var b bytes.Buffer
 if err:=png.Encode(&b,im);err!=nil {t.Fatal(err)}
 a:=v.Entries["2"];a.X=62;a.Y=18;a.W=32;a.Style=&EntryStyle{ButtonHeight:60,LabelImage:"data:image/png;base64,"+base64.StdEncoding.EncodeToString(b.Bytes())};v.Entries["2"]=a
 i:=0;for _,e:=range native.Pages[41].Entries { k:=string(rune('0'+e.Slot));if e.Action==0||k=="2"{continue};a:=v.Entries[k];a.X=7;a.Y=19+float64(i)*9;a.W=49;a.Size=2.4;v.Entries[k]=a;i++ }
 x,y:=25,75;v.Style=&PageStyle{MapOverviewZoom:200,MapOverviewPanX:&x,MapOverviewPanY:&y,MapOverviewPlayer:true,MapOverviewWaypoint:true,MapOverviewBlips:true,MapOverviewCentered:true};theme.Pages["41"]=v
 return theme
}
func TestMapCropModel(t *testing.T){
 theme:=mapCropFixture(t);v:=theme.Pages["41"]
 if err:=theme.validate();err!=nil {t.Fatal(err)}
 b:=styleRecord(41,v);if len(b)!=144||le.Uint32(b[80:])!=15||le.Uint32(b[128:])!=200||le.Uint32(b[132:])!=25||le.Uint32(b[136:])!=75||le.Uint32(b[140:])!=0{t.Fatal("crop record")}
 dir:=t.TempDir();_,err:=pageHTML(native.Pages[41],v,dir);if err!=nil{t.Fatal(err)}
 css,err:=os.ReadFile(filepath.Join(dir,"style.css"));if err!=nil{t.Fatal(err)}
 for _,word:=range []string{"background-size:200% 200%","background-position:25% 75%","width:28.350000cqw"}{if !strings.Contains(string(css),word){t.Fatalf("missing %q",word)}}
 v.Style.MapOverviewZoom=401;if validOverviewMarker(41,v){t.Fatal("invalid zoom")};v.Style.MapOverviewZoom=100;if len(styleRecord(41,v))!=128{t.Fatal("legacy length")}
 v.Style.MapOverviewPanX=new(int);*v.Style.MapOverviewPanX=-1;if validOverviewMarker(41,v){t.Fatal("invalid pan")}
}
func TestMapCropExport(t *testing.T){
 if os.Getenv("MENUFORGE_CROP_INTEGRATION")!="1"{t.Skip("set MENUFORGE_CROP_INTEGRATION=1")}
 theme:=mapCropFixture(t);browser,err:=browserPath();if err!=nil{t.Fatal(err)}
 ctx,cancel:=context.WithTimeout(context.Background(),2*time.Minute);defer cancel()
 path,err:=exportWorkspace(ctx,browser,t.TempDir(),theme,Imported{},640,360);if err!=nil{t.Fatal(err)}
 actual,err:=reopenWorkspace(path);if err!=nil{t.Fatal(err)}
 if actual.Pages["41"].Style.MapOverviewZoom!=200{t.Fatal("lost crop")}
 target,err:=bindSaveTarget(path);if err!=nil{t.Fatal(err)}
 v:=actual.Pages["41"];v.Style.MapOverviewZoom=300;actual.Pages["41"]=v
 backup,err:=saveWorkspace(ctx,browser,target,actual,Imported{});if err!=nil{t.Fatal(err)}
 reopened,err:=reopenWorkspace(path);if err!=nil||reopened.Pages["41"].Style.MapOverviewZoom!=300{t.Fatal("save/reopen",err)}
 old,err:=reopenWorkspace(backup);if err!=nil||old.Pages["41"].Style.MapOverviewZoom!=200{t.Fatal("backup",err)}
}
