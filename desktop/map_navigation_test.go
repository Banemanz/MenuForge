package main
import "testing"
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
