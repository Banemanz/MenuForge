package main
import (
 "context"
 "os"
 "path/filepath"
 "strconv"
 "testing"
 "time"
)
func TestPausePreview(t *testing.T){
 theme:=referenceTheme();v:=theme.Pages["41"]
 i:=0;for _,e:=range native.Pages[41].Entries { if e.Action==0{continue}; k:=strconv.Itoa(e.Slot);a:=v.Entries[k];a.X=7;a.Y=19+float64(i)*9;a.W=49;a.Size=2.4;v.Entries[k]=a;i++ }
 v.PauseMap=&PauseMapWidget{MapWidget:MapWidget{X:65,Y:18,W:30,H:60,Enabled:true},Player:true,Waypoint:true,Blips:true};theme.Pages["41"]=v
 if err:=theme.validate();err!=nil{t.Fatal(err)}
 b:=widgetLayout(native.Pages[41],v);if len(b)!=528||string(b[:4])!="HWR3"||le.Uint32(b[8:])!=16||le.Uint32(b[496:])!=6500||le.Uint32(b[500:])!=1800||le.Uint32(b[524:])!=7{t.Fatal("preview record")}
 if v.PauseMap.valid(5){t.Fatal("preview allowed on wrong page")};v.PauseMap.Enabled=false;if len(widgetLayout(native.Pages[41],v))!=496{t.Fatal("disabled widget changed record")};v.PauseMap.Enabled=true
 for _,t0:=range []Theme{referenceTheme(),defaultTheme()}{for _,p:=range t0.Pages{if p.PauseMap!=nil{t.Fatal("preset/default changed")}}}
 if os.Getenv("HUDIMIZER_PREVIEW_INTEGRATION")!="1"{return}
 browser,err:=browserPath();if err!=nil{t.Fatal(err)};ctx,cancel:=context.WithTimeout(context.Background(),2*time.Minute);defer cancel()
 path,err:=exportWorkspace(ctx,browser,t.TempDir(),theme,Imported{},640,360);if err!=nil{t.Fatal(err)}
 actual,err:=reopenWorkspace(path);if err!=nil{t.Fatal(err)};if !actual.Pages["41"].PauseMap.Enabled||!actual.Pages["41"].PauseMap.Blips{t.Fatal("lost optional preview")}
 layout,err:=os.ReadFile(filepath.Join(path,"41","layout.sfm"));if err!=nil{t.Fatal(err)};if !pauseMapLayoutClear(layout,actual.Pages["41"].PauseMap){t.Fatal("valid layout rejected")}
 overlap:=*actual.Pages["41"].PauseMap;overlap.X=7;overlap.Y=19;if pauseMapLayoutClear(layout,&overlap){t.Fatal("hidden button overlap accepted")}
 b,err=os.ReadFile(filepath.Join(path,"41","widgets.hwr"));if err!=nil||len(b)!=528{t.Fatal("exported HWR3",err)}
 b,err=os.ReadFile(filepath.Join(path,"menu_table.bin"));if err!=nil||string(b)!=string(nativeRaw){t.Fatal("native table changed",err)}
}
