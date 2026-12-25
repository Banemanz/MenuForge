package main

import ("testing";"os";"context";"time";"strconv";"fmt";"path/filepath")

func TestMapEffectsRecords(t *testing.T) {
 for _, p := range native.Pages {
  v := referenceTheme().Pages["41"]
  v.PauseMap = &PauseMapWidget{MapWidget:MapWidget{X:65,Y:18,W:30,H:60,Enabled:true},Player:true}
  want := fullStatic(p.ID) && !liveRows(p.ID)
  if v.PauseMap.valid(p.ID)!=want { t.Fatalf("page %d compatibility",p.ID) }
 }
 for _, id := range []int{5,34,41} {
  p:=native.Pages[id];v:=referenceTheme().Pages["41"]
  if id==5 {v.Map=&MapWidget{X:10,Y:15,W:80,H:65,Enabled:true}} else {v.PauseMap=&PauseMapWidget{MapWidget:MapWidget{X:65,Y:18,W:30,H:60,Enabled:true},Player:true}}
  // Use native entries appropriate to the page.
  v.Entries=referenceTheme().Pages[map[int]string{5:"5",34:"34",41:"41"}[id]].Entries
  a:=30;v.MapEffects=&MapEffects{Stretch:true,KeyWater:true,WaterAlpha:&a,Left:15,ReplacementColor:"#123456"}
  if !v.MapEffects.valid(id) {t.Fatal("valid effects rejected")}
  b:=widgetLayout(p,v);if len(b)!=592||string(b[:4])!="HWR5"||le.Uint32(b[528:])!=7||le.Uint32(b[532:])!=0x728cb0||le.Uint32(b[540:])!=30||le.Uint32(b[560:])!=0x123456{t.Fatal("HWR5 mismatch")}
  v.MapEffects.ReplacementColor="";b=widgetLayout(p,v);if len(b)!=560||string(b[:4])!="HWR4"{t.Fatal("HWR4 compatibility")}
  v.MapEffects.Left=51;if v.MapEffects.valid(id){t.Fatal("invalid fade accepted")}
  v.MapEffects.Left=0;v.MapEffects.ReplacementColor="bad";if v.MapEffects.valid(id){t.Fatal("invalid color accepted")}
 }
}

func TestMapEffectsExport(t *testing.T) {
 if os.Getenv("MENUFORGE_EFFECTS_INTEGRATION")!="1" {t.Skip("set MENUFORGE_EFFECTS_INTEGRATION=1")}
 theme:=referenceTheme()
 scene:=theme.Pages["1"]
 scene.Motion=&SceneMotion{Mode:"horizontal",Period:10,Amount:5}
 scene.Layers=[]Layer{{Name:"moving",Kind:"panel",W:5,H:5,Opacity:1,Color:"#ff0000",MoveWithScene:true},{Name:"fixed",Kind:"panel",X:5,W:5,H:5,Opacity:1,Color:"#00ff00"}}
 scene.Layers=append(scene.Layers,Layer{Kind:"panel",X:10,W:5,H:5,Opacity:1,Front:true,Color:"#0000ff",Animation:&ElementMotion{Trigger:1,Keys:[]MotionKey{{0,0,0,100,100},{35,12,-8,150,50},{100,0,0,100,100}},DX:10,Period:1500,Scale:130,Opacity:50}},Layer{Kind:"ellipse",X:20,W:4,H:4,Opacity:0.8,Front:true,Color:"#ffffff",Animation:&ElementMotion{DY:-8,Period:3000,Scale:80,Opacity:0}})
 scene.Layers[2].Animation.Node=19
 scene.Layers[3].Animation.Parent=19
 scene.Layers[3].Animation.Source=6
 scene.Layers[3].Animation.Effect=4
 scene.Layers[3].Animation.Once=true
 theme.Pages["1"]=scene
 for _,id:=range []int{34,41} {
  k:=strconv.Itoa(id);v:=theme.Pages[k];i:=0
  for _,e:=range native.Pages[id].Entries {if e.Action==0 {continue};key:=strconv.Itoa(e.Slot);a:=v.Entries[key];a.X=7;a.Y=19+float64(i)*9;a.W=49;a.Size=2.4;v.Entries[key]=a;i++}
  if id==34 {v.Layers=append(v.Layers,Layer{Kind:"panel",X:65,Y:1,W:20,H:8,Opacity:1,Color:"#131c24",Front:true,Animation:&ElementMotion{Period:1000,Scale:100,Opacity:100,Click:2,Order:3,Accent:"#ffbb66",Ink:"#33bbff",Align:"right",Template:"CJ · {clock}\nHP {accent}{bold}{italic}{dim}{health}%{reset}"}})}
  v.PauseMap=&PauseMapWidget{MapWidget:MapWidget{X:65,Y:18,W:30,H:60,Enabled:true},Player:true};v.MapEffects=&MapEffects{Viewport:true,Zoom:180,KeyWater:true,ReplacementColor:"#123456",Left:15,Right:12};theme.Pages[k]=v
 }
 v:=theme.Pages["5"];v.Map=&MapWidget{X:7,Y:15,W:86,H:69,Enabled:true};v.MapEffects=&MapEffects{Stretch:true,Top:20,Bottom:12,ReplacementColor:"#112233"};v.Style=radarExample();v.Style.MainArt=testMapPNG(128,128);v.Style.FullMap=true;v.Style.GPS=true;v.Style.RouteColor="#fcb445";v.Style.RouteWidth=7;v.Style.CompactLegend=true;v.Style.RouteOutline="#222222";v.Style.MapRadarHidden=[]int{1,63};v.Style.RouteDash=true;v.Style.MapInfo=true;v.Style.MapLegendScale=130;v.Style.RadarArt=map[string]string{"41":testMapPNG(32,32)};theme.Pages["5"]=v
 browser,err:=browserPath();if err!=nil{t.Fatal(err)};ctx,cancel:=context.WithTimeout(context.Background(),2*time.Minute);defer cancel()
 path,err:=exportWorkspace(ctx,browser,t.TempDir(),theme,Imported{},640,360);if err!=nil{t.Fatal(err)}
 got,err:=reopenWorkspace(path);if err!=nil{t.Fatal(err)}
 checkSpriteExport(t,path,got)
 if !got.Pages["1"].Layers[0].MoveWithScene {t.Fatal("motion flag lost")}
 for _,name:=range []string{"scene.txd","overlay.txd"}{
  tex,e:=readCompiledAsset(filepath.Join(path,"01",name),packedLimit)
  if e!=nil||len(tex)<144+640*360*4{t.Fatal(name,e)}
  pixel:=func(x int)uint32{return le.Uint32(tex[144+4*(640*8+x):])}
  if name=="scene.txd"&&(pixel(10)!=0xffff0000||pixel(45)==0xff00ff00){t.Fatalf("scene %x %x",pixel(10),pixel(45))}
  if name=="overlay.txd"&&(pixel(10)!=0||pixel(45)!=0xff00ff00){t.Fatalf("overlay %x %x",pixel(10),pixel(45))}
 }
 badge,err:=readCompiledAsset(filepath.Join(path,"34","sprites.mfq"),packedLimit)
 if out:=os.Getenv("MENUFORGE_SPRITE_FIXTURES");out!=""{if err:=os.WriteFile(filepath.Join(out,"34.mfq"),badge,0600);err!=nil{t.Fatal(err)}}
 if err!=nil||len(badge)<4||string(badge[:4])!="MFQ7"||!got.Pages["5"].Style.CompactLegend{t.Fatal("bound badge or reflow lost",err)}
 if got.Pages["5"].Style.MapRadarIcons["41"].Scale!=150{t.Fatal("lost radar override")}
 for _,id:=range []int{5,34,41}{k:=strconv.Itoa(id);if got.Pages[k].MapEffects.ReplacementColor!=theme.Pages[k].MapEffects.ReplacementColor{t.Fatal("effect lost",id)};b,err:=os.ReadFile(filepath.Join(path,fmt.Sprintf("%02d",id),"widgets.hwr"));want:=624;if id==5{want=592};if err!=nil||len(b)!=want{t.Fatal("HWR record",id,err)}}
}

func TestMapViewportRecord(t *testing.T){
 v:=referenceTheme().Pages["41"];v.PauseMap=&PauseMapWidget{MapWidget:MapWidget{X:30,Y:20,W:60,H:60,Enabled:true},Player:true};x,y:=0,100;v.MapEffects=&MapEffects{Viewport:true,Zoom:200,PanX:&x,PanY:&y,KeyWater:true};b:=widgetLayout(native.Pages[41],v);if len(b)!=624||string(b[:4])!="HWR6"||le.Uint32(b[528:])!=10||le.Uint32(b[592:])!=200||le.Uint32(b[596:])!=0||le.Uint32(b[600:])!=100{t.Fatal("viewport record")};if !v.MapEffects.valid(41)||v.MapEffects.valid(5){t.Fatal("viewport scope")};v.MapEffects.Stretch=true;if v.MapEffects.valid(41){t.Fatal("ambiguous aspect mode")}
}
