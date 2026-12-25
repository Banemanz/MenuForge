#include <cassert>
#include <cstdio>
#include "core.hpp"
#include "map_overview.hpp"
#include "driving.hpp"
int main(){
 assert(!routeDue(true,false,749,900)&&!routeDue(true,false,750,899)&&routeDue(true,false,750,900));
 assert(!routeDue(true,true,249,3600)&&routeDue(true,true,250,3600));
 assert(!routeDue(true,true,250,3599)&&!routeDue(true,false,250,3600));
 assert(routeDue(false,false,0,0));
 assert(!routeDue(true,true,499,500)&&routeDue(true,true,500,144));
 assert(!routeDue(true,true,60000,143)&&!routeDue(true,false,2499,500));
 assert(routeDue(true,false,2500,0));
 RoadPoint a{-2,0},b{2,0};
 assert(radarSegment(a,b,.9f)&&a.x<-.899f&&b.x>.899f);
 a={-2,1};b={2,1};assert(!radarSegment(a,b,.9f));
 static RadarRoad radar{};static GuideMesh mesh{};static RoadPath path{};
 Guide display{};display.info=true;display.target=true;display.road=&path;display.clip={0,0,640,360};
 display.metres=1000;mesh.build(display);auto km=mesh.count;
 display.metres=1049;mesh.build(display);assert(mesh.count==km);
 display.metres=1050;mesh.build(display);assert(mesh.count!=km);
 display.metres=999;mesh.build(display);assert(mesh.count!=km);
 View badge{0,0,210,70};
 for(u32 i=0;i<=1440;i++){
  mesh.count=0;mesh.readout(badge,badge,i,true,0xffffffff);assert((mesh.count>0)==(i<1440));
  mesh.count=0;mesh.readout(badge,badge,i,false,0xffffffff);assert((mesh.count>0)==(i<=100));
 }
 path.count=3;path.points[0]={-2,0};path.points[1]={0,0};path.points[2]={0,2};
 path.metres=4;
 assert(!roadRefresh(true,path,499,81,{9,0},0));
 assert(roadRefresh(true,path,500,81,{9,0},0));
 assert(!roadRefresh(true,path,500,81,{0,2},0));
 assert(roadRefresh(true,path,500,0,{0,0},-10));
 assert(!roadRefresh(true,path,500,0,{0,0},9));
 assert(remainingRoad(path,{0,1})==1&&remainingRoad(path,{50,50})==4&&remainingRoad(path,{0,2})==0);
 auto start=roadStart(path,{0,1});
 Guide pause{};pause.clip={0,0,200,200};pause.world={-2890,-2890,5980,5980};
 pause.road=&path;pause.routeNext=start.next;pause.routeHead=start.point;
 mesh.build(pause);assert(mesh.count==24&&mesh.vertices[0].y>98.99f&&mesh.vertices[0].y<99.01f);
 pause.routeNext=0;mesh.build(pause);assert(mesh.count==48);
 assert(start.next==2&&start.point.x==0&&start.point.y==1);
 start=roadStart(path,{50,10});assert(start.next==1&&start.point.x==-2);
 RadarAxes axes={{100,100},{180,100},{100,40}};
 auto identity=[](RoadPoint p){return p;};
 radar.build(path,identity,axes,3,false,0xffff0000,mesh,nullptr,0,0,50);
 assert(mesh.count==12&&routeInk(0xffff0000,50)==0x80ff0000);
 radar.build(path,identity,axes,3,false,0xffff0000,mesh,nullptr,2,0,0);
 assert(!mesh.count);
 radar.build(path,identity,axes,3,true,0xffff0000,mesh);
 assert(radar.count>2&&mesh.count==12*radar.count);
 for(u32 j=0;j<radar.count;j++){
  auto line=radar.lines[j];
  assert(guideLength(line.b.x-line.a.x,line.b.y-line.a.y)<11);
 }
 assert(distanceFromHead(path,{{0,1},2})==1&&distanceFromHead(path,{{},3})==0);
 for(int i=0;i<10000;i++){
  float offset=(i%200-100)/60.f;
  radar.build(path,[&](RoadPoint p){return RoadPoint{-p.y,p.x+offset};},axes,1+i%10,i%2,0xffff0000,mesh);
  if(!offset)assert(mesh.count==24);
  for(u32 j=0;j<mesh.count;j++){
   auto v=mesh.vertices[j];float x=(v.x-100)/80,y=(v.y-100)/60;
   assert(x*x+y*y<=1.00001f);
  }
 }
 path.count=RoadPath::Max;
 for(u32 i=0;i<path.count;i++)path.points[i]={i%2?2.f:-2.f,0};
 radar.build(path,identity,axes,3,true,0xffff0000,mesh);
 assert(radar.count==RoadPath::Max&&mesh.count==12*RoadPath::Max);
 // Walking starts between nodes. Keep a visible line even at pedestrian radar range.
 path.count=4;
 path.points[0]={45,12};path.points[1]={90,12};path.points[2]={90,45};path.points[3]={220,45};
 RoadPoint walker={0,0};
 auto local=[](RoadPoint p){return RoadPoint{p.x/180,p.y/180};};
 radar.build(path,local,axes,3,false,0xff72eace,mesh,&walker);
 assert(radar.count==3&&mesh.count==36);
 walker={65,12};
 radar.build(path,local,axes,3,false,0xff72eace,mesh,&walker);
 assert(radar.count==3&&radar.lines[0].a.x>128);
 puts("PASS driving route cadence, misses, crossing segments and 10000 circular radar projections");
}
