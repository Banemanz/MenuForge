package main

import (
 "bytes"
 "context"
 "encoding/json"
 "os"
 "testing"
 "time"
)

func TestStarterInstall(t *testing.T) {
 raw,err:=web.ReadFile("web/example-theme.json");if err!=nil{t.Fatal(err)}
 var th Theme
 dec:=json.NewDecoder(bytes.NewReader(raw));dec.DisallowUnknownFields();if err:=dec.Decode(&th);err!=nil{t.Fatal(err)}
 if err:=th.validate();err!=nil{t.Fatal(err)}
 js,err:=web.ReadFile("web/data.js");if err!=nil||!bytes.HasPrefix(js,append(append([]byte("window.EXAMPLE="),bytes.TrimSpace(raw)...),';')){t.Fatal("editor and install default differ")}
 if th.Pages["41"].PauseMap==nil||!th.Pages["41"].MapEffects.Viewport{t.Fatal("missing map preview")}
 applyStarterMap(&th)
 if err:=th.validate();err!=nil{t.Fatal(err)}
 parent:=os.Getenv("HUDIMIZER_STARTER_EXPORT");if parent==""{return}
 browser,err:=browserPath();if err!=nil{t.Fatal(err)}
 ctx,cancel:=context.WithTimeout(context.Background(),4*time.Minute);defer cancel()
 path,err:=exportWorkspace(ctx,browser,parent,th,Imported{},1280,720);if err!=nil{t.Fatal(err)}
 got,err:=reopenWorkspace(path);if err!=nil{t.Fatal(err)}
 a,_:=json.Marshal(th);b,_:=json.Marshal(got);if !bytes.Equal(a,b){t.Fatal("starter roundtrip changed")}
 t.Log("exported and reopened 44-page 1280x720 starter workspace",path)
}
