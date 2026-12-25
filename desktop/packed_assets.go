package main

import (
 "bytes"
 "errors"
 "fmt"
 "os"
 "path/filepath"
)

// MFC1: private lossless disk envelope, not a RenderWare texture format.
// Header: magic, decoded byte count, payload byte count, FNV-1a decoded hash.
// Payload uses bounded LZ sequences: high nibble literal length, low nibble
// match length minus 4, 255-byte length extensions, little-endian 16-bit offset.
// Files remain raw when the envelope would not save at least 16 bytes.
const packedLimit = (64 << 20) + 512
func packedHash(b []byte) uint32 { h:=uint32(2166136261);for _,v:=range b{h=(h^uint32(v))*16777619};return h }
func packedLength(out []byte,n int) []byte { for n>=255 {out=append(out,255);n-=255};return append(out,byte(n)) }
// Keep the smaller exact encoding. The second pass indexes the tail of
// matched runs, retaining useful pixel patterns skipped by the fast parser.
func packAsset(src []byte) []byte {
 fast:=packPass(src,false)
 if len(src)<16384||len(src)>packedLimit||len(fast)<len(src)/128{return fast}
 dense:=packPass(src,true)
 if len(dense)<len(fast){return dense}
 return fast
}
func packPass(src []byte,dense bool) []byte {
 if len(src)<64||len(src)>packedLimit{return src}
 table:=make([]int,1<<16);out:=make([]byte,16, len(src)/8+16);anchor,i:=0,0
 emit:=func(end,offset,match int){
  lit:=end-anchor;at:=len(out);out=append(out,0);l:=lit;if l>15{l=15};out[at]=byte(l<<4)
  if lit>=15{out=packedLength(out,lit-15)};out=append(out,src[anchor:end]...)
  if match==0{return};out=append(out,byte(offset),byte(offset>>8));m:=match-4;if m>=15{out[at]|=15;out=packedLength(out,m-15)}else{out[at]|=byte(m)}
 }
 for i+4<=len(src){
  word:=le.Uint32(src[i:]);k:=(word*2654435761)>>16;prev:=table[k]-1;table[k]=i+1
  if prev<0||i-prev>65535||le.Uint32(src[prev:])!=word{i++;continue}
  m:=4;for i+m<len(src)&&src[prev+m]==src[i+m]{m++}
  emit(i,i-prev,m)
  if dense{
   j:=i+m-12;if j<=i{j=i+1}
   for ;j<i+m&&j+4<=len(src);j++{table[(le.Uint32(src[j:])*2654435761)>>16]=j+1}
  }
  i+=m;anchor=i
  if len(out)>=len(src)-16{return src}
 }
 emit(len(src),0,0)
 if len(out)>=len(src)-16{return src}
 copy(out,"MFC1");le.PutUint32(out[4:],uint32(len(src)));le.PutUint32(out[8:],uint32(len(out)-16));le.PutUint32(out[12:],packedHash(src));return out
}
func unpackAsset(b []byte,limit int64)([]byte,error){
 if int64(len(b))>limit{return nil,errors.New("asset exceeds limit")}
 if len(b)<4||string(b[:4])!="MFC1"{return b,nil}
 bad:=errors.New("invalid MFC1 asset")
 if len(b)<17{return nil,bad};size:=int64(le.Uint32(b[4:]));if size<=0||size>limit||size>packedLimit||int64(len(b))>=size||int64(le.Uint32(b[8:]))!=int64(len(b)-16){return nil,bad}
 dst:=make([]byte,int(size));i,o:=16,0
 length:=func(n int)(int,bool){if n!=15{return n,true};for{if i>=len(b){return 0,false};v:=int(b[i]);i++;n+=v;if n>len(dst){return 0,false};if v!=255{return n,true}}}
 for i<len(b){
  token:=b[i];i++;lit,ok:=length(int(token>>4));if !ok||lit>len(b)-i||lit>len(dst)-o{return nil,bad};copy(dst[o:],b[i:i+lit]);i+=lit;o+=lit
  if i==len(b){if token&15!=0||o!=len(dst)||packedHash(dst)!=le.Uint32(b[12:]){return nil,bad};return dst,nil}
  if len(b)-i<2{return nil,bad};offset:=int(le.Uint16(b[i:]));i+=2;if offset==0||offset>o{return nil,bad}
  m,ok:=length(int(token&15));if !ok||m+4>len(dst)-o{return nil,bad};m+=4;for j:=0;j<m;j++{dst[o+j]=dst[o+j-offset]};o+=m
 }
 return nil,bad
}
func readCompiledAsset(path string,limit int64)([]byte,error){b,e:=boundedFile(path,limit);if e!=nil{return nil,e};return unpackAsset(b,limit)}
var packedNames=[]string{"menu.txd","live.txd","background.txd","text.txd","scene.txd","overlay.txd","map-preview.hmp","sprites.mfq"}
// Only invoked on unpublished staging directories. Canonical hashes continue
// to describe decoded bytes. References, HTML, INI and editable JSON stay raw.
func compactGenerated(root string)(map[string]string,error){
 sums:=map[string]string{}
 paths:=[]string{"cursor.txd"};for _,p:=range native.Pages{for _,n:=range packedNames{paths=append(paths,fmt.Sprintf("%02d/%s",p.ID,n))}}
 for _,rel:=range paths{path:=filepath.Join(root,filepath.FromSlash(rel));raw,e:=readCompiledAsset(path,packedLimit);if os.IsNotExist(e){continue};if e!=nil{return nil,e};encoded:=packAsset(raw);decoded,e:=unpackAsset(encoded,packedLimit);if e!=nil||!bytes.Equal(raw,decoded){return nil,fmt.Errorf("lossless verification failed: %s",rel)};if e=os.WriteFile(path,encoded,0644);e!=nil{return nil,e};sums[rel]=hash(raw)}
 return sums,nil
}
func verifyPackedAssets(root string,sums map[string]string)error{
 // Never resolve arbitrary manifest-controlled paths.
 allowed:=map[string]bool{"cursor.txd":true};for _,p:=range native.Pages{for _,n:=range packedNames{allowed[fmt.Sprintf("%02d/%s",p.ID,n)]=true}}
 for rel,sum:=range sums{if !allowed[rel]{return errors.New("invalid packed asset path")};b,e:=readCompiledAsset(filepath.Join(root,filepath.FromSlash(rel)),packedLimit);if e!=nil||hash(b)!=sum{return fmt.Errorf("compiled asset differs: %s",rel)}}
 return nil
}
