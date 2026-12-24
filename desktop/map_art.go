package main

import (
 "bytes"
 "errors"
 "image/color"
 "image/png"
)

func (v VisualPage) compiledArt() string {
 if v.Map!=nil&&v.Map.Enabled&&v.Style!=nil{return v.Style.MainArt}
 if v.PauseMap!=nil&&v.PauseMap.Enabled{return v.PauseMap.Art}
 return ""
}
func mapArtData(s string)([]byte,error){
 _,b,err:=assetData(s,map[string]string{"image/png":"png"});if err!=nil{return nil,err}
 cfg,err:=png.DecodeConfig(bytes.NewReader(b));if err!=nil||cfg.Width<1||cfg.Width!=cfg.Height||cfg.Width>2048{return nil,errors.New("map artwork must be a square PNG up to 2048x2048")};return b,nil
}
func validMapArt(s string)bool{if s==""{return true};_,err:=mapArtData(s);return err==nil}
func encodeMapArt(s string)([]byte,error){
 b,err:=mapArtData(s);if err!=nil{return nil,err};im,err:=png.Decode(bytes.NewReader(b));if err!=nil{return nil,err}
 r:=im.Bounds();w,h:=r.Dx(),r.Dy();if w<1||w!=h||w>2048{return nil,errors.New("invalid map artwork dimensions")}
 out:=make([]byte,16+w*h*4);copy(out,"HMP1");le.PutUint32(out[4:],uint32(w));le.PutUint32(out[8:],uint32(h))
 for y:=0;y<h;y++{for x:=0;x<w;x++{p:=color.NRGBAModel.Convert(im.At(r.Min.X+x,r.Min.Y+y)).(color.NRGBA);i:=16+4*(y*w+x);out[i],out[i+1],out[i+2],out[i+3]=p.B,p.G,p.R,p.A}}
 return out,nil
}
