package main

import (
 "bytes"
 "context"
 "encoding/base64"
 "encoding/json"
 "image"
 "image/color"
 "image/png"
 "os"
 "path/filepath"
 "testing"
 "time"
)
func testMapPNG(w,h int)string{im:=image.NewNRGBA(image.Rect(0,0,w,h));im.SetNRGBA(0,0,color.NRGBA{17,34,51,128});var b bytes.Buffer;png.Encode(&b,im);return "data:image/png;base64,"+base64.StdEncoding.EncodeToString(b.Bytes())}
func TestMapArt(t *testing.T){
 a:=testMapPNG(2,2);b,err:=encodeMapArt(a);if err!=nil||len(b)!=32||string(b[:4])!="HMP1"||!bytes.Equal(b[16:20],[]byte{51,34,17,128}){t.Fatal("alpha codec",err,b)}
 if validMapArt(testMapPNG(2,3))||validMapArt("data:image/png;base64,AAAA"){t.Fatal("bad image accepted")}
 var th Theme;rawTheme,_:=web.ReadFile("web/example-theme.json");if err=json.Unmarshal(rawTheme,&th);err!=nil{t.Fatal(err)};v:=th.Pages["41"];v.PauseMap.Art=a;th.Pages["41"]=v;if err=th.validate();err!=nil{t.Fatal(err)}
 parent:=os.Getenv("MENUFORGE_ART_EXPORT");if parent==""{return};browser,err:=browserPath();if err!=nil{t.Fatal(err)}
 ctx,cancel:=context.WithTimeout(context.Background(),4*time.Minute);defer cancel();path,err:=exportWorkspace(ctx,browser,parent,th,Imported{},640,360);if err!=nil{t.Fatal(err)}
 got,err:=reopenWorkspace(path);if err!=nil||got.Pages["41"].PauseMap.Art!=a{t.Fatal("roundtrip",err)}
 file:=filepath.Join(path,"41","map-preview.hmp");raw,err:=os.ReadFile(file);if err!=nil||!bytes.Equal(raw,b){t.Fatal("compiled art",err)};raw[20]^=1;if err=os.WriteFile(file,raw,0644);err!=nil{t.Fatal(err)};if _,err=reopenWorkspace(path);err==nil{t.Fatal("tampered map accepted")}
}
