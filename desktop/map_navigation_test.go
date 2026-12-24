package main
import ("testing";"os";"encoding/json";"context";"time";"path/filepath")
func TestMapNavigationFlag(t *testing.T){
 v:=referenceTheme().Pages["41"]
 v.PauseMap=&PauseMapWidget{MapWidget:MapWidget{X:65,Y:18,W:30,H:60,Enabled:true},Player:true,ReadOnly:true}
 if !v.PauseMap.valid(41)||v.PauseMap.valid(34){t.Fatal("read-only override scope")}
 b:=widgetLayout(native.Pages[41],v);if le.Uint32(b[524:])!=9{t.Fatal("read-only flag")}
 v.PauseMap.ReadOnly=false;b=widgetLayout(native.Pages[41],v);if le.Uint32(b[524:])!=1{t.Fatal("click default")}
}
func TestEmbeddedStarterMaps(t *testing.T){
 a:=starterMaps();for _,s:=range a{if !validMapArt(s){t.Fatal("bad starter image")}}
}

func TestPresetMapRaster(t *testing.T){
 parent:=os.Getenv("HUDIMIZER_PRESET_MAP_TEST_DIR");if parent==""{t.Skip("set HUDIMIZER_PRESET_MAP_TEST_DIR to the Chromium preset fixture folder")}
 browser,err:=browserPath();if err!=nil{t.Fatal(err)};ctx,cancel:=context.WithTimeout(context.Background(),time.Minute);defer cancel()
 c,cleanup,err:=openRenderer(ctx,browser,1280,720);if err!=nil{t.Fatal(err)};defer cleanup()
 for _,name:=range []string{"iv","rdr","v"}{
  b,err:=os.ReadFile(filepath.Join(parent,name+".json"));if err!=nil{t.Fatal(err)};var v VisualPage;if err=json.Unmarshal(b,&v);err!=nil{t.Fatal(err)}
  th:=referenceTheme();th.Pages["41"]=v;if err=th.validate();err!=nil{t.Fatal(name,err)}
  doc,err:=pageHTML(native.Pages[41],v,t.TempDir());if err!=nil{t.Fatal(err)};_,layout,_,err:=raster(c,doc,native.Pages[41],1280,720);if err!=nil||!pauseMapLayoutClear(layout,v.PauseMap){t.Fatal(name,"actual raster overlap",err)}
 }
}
