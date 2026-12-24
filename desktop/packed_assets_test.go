package main

import (
 "bytes"
 "math/rand"
 "os"
 "path/filepath"
 "testing"
)

func TestPackedAssets(t *testing.T){
 rng:=rand.New(rand.NewSource(29))
 for n:=1;n<=65536;n=n*2+1 {
  for kind:=0;kind<4;kind++{raw:=make([]byte,n);switch kind{case 0:rng.Read(raw);case 1:for i:=range raw{raw[i]=byte(i%13)};case 2:for i:=range raw{raw[i]=byte(rng.Intn(4))};case 3:for i:=range raw{raw[i]=byte(i/300)}}
   b:=packAsset(raw);got,e:=unpackAsset(b,packedLimit);if e!=nil||!bytes.Equal(got,raw)||len(b)>len(raw){t.Fatal(n,kind,e)}
   if bytes.HasPrefix(b,[]byte("MFC1")){if _,e:=unpackAsset(b,int64(n-1));e==nil{t.Fatal("over-limit decode")};bad:=bytes.Clone(b);bad[12]^=1;if _,e:=unpackAsset(bad,packedLimit);e==nil{t.Fatal("checksum")};for i:=4;i<len(b)&&i<100;i++{if _,e:=unpackAsset(b[:i],packedLimit);e==nil{t.Fatal("truncation",i)}}}
  }
 }
}
// Cross-language fixture and byte-for-byte audit of the previous full install.
// Optional root is a COPY in a staging directory; this test writes no files there.
func TestPackedWorkspaceAudit(t *testing.T){
 root:=os.Getenv("MENUFORGE_PACK_AUDIT");if root==""{t.Skip("set MENUFORGE_PACK_AUDIT")}
 out:=os.Getenv("MENUFORGE_PACK_FIXTURES");var rawTotal,packedTotal int64;count:=0
 for _,p:=range native.Pages{for _,n:=range packedNames{rel:=filepath.Join(fmtPage(p.ID),n);raw,e:=readCompiledAsset(filepath.Join(root,rel),packedLimit);if os.IsNotExist(e){continue};if e!=nil{t.Fatal(e)};b:=packAsset(raw);got,e:=unpackAsset(b,packedLimit);if e!=nil||!bytes.Equal(got,raw){t.Fatal(rel,e)};rawTotal+=int64(len(raw));packedTotal+=int64(len(b));count++
 if out!=""&&bytes.HasPrefix(b,[]byte("MFC1")){name:=fmtPage(p.ID)+"-"+n;if e=os.WriteFile(filepath.Join(out,name+".mfc"),b,0644);e!=nil{t.Fatal(e)};if e=os.WriteFile(filepath.Join(out,name+".raw"),raw,0644);e!=nil{t.Fatal(e)}}
 }}
 t.Logf("%d assets: %d -> %d bytes (%.2f%% reduction)",count,rawTotal,packedTotal,100*(1-float64(packedTotal)/float64(rawTotal)))
}
func fmtPage(n int)string{return string([]byte{byte('0'+n/10),byte('0'+n%10)})}

func TestCompactCopy(t *testing.T){
 source:=os.Getenv("MENUFORGE_PACK_AUDIT");if source==""{t.Skip("set MENUFORGE_PACK_AUDIT")}
 parent:=t.TempDir();dst,e:=compactCopy(source,parent);if e!=nil{t.Fatal(e)}
 a,e:=os.ReadFile(filepath.Join(source,"theme.json"));if e!=nil{t.Fatal(e)};b,e:=os.ReadFile(filepath.Join(dst,"theme.json"));if e!=nil||!bytes.Equal(a,b){t.Fatal("theme changed",e)}
 for _,p:=range native.Pages{for _,n:=range packedNames{rel:=filepath.Join(fmtPage(p.ID),n);x,e:=readCompiledAsset(filepath.Join(source,rel),packedLimit);if os.IsNotExist(e){continue};if e!=nil{t.Fatal(e)};y,e:=readCompiledAsset(filepath.Join(dst,rel),packedLimit);if e!=nil||!bytes.Equal(x,y){t.Fatal("migration differs",rel,e)}}}
 b,e=os.ReadFile(filepath.Join(dst,"menuforge.ini"));if e!=nil||!bytes.Contains(b,[]byte("[MenuForge]")){t.Fatal("INI migration",e)}
 if _,e=compactCopy(source,parent);e==nil{t.Fatal("overwrite accepted")}
}
