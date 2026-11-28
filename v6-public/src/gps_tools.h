#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include "clock_tools.h"
namespace gps_tools {
struct Fix {
  double lat,lon;uint32_t epoch,received;bool valid,radio;
  Fix(double latitude=0,double longitude=0,uint32_t stamp=0,uint32_t at=0,bool ok=false,bool fromRadio=false):lat(latitude),lon(longitude),epoch(stamp),received(at),valid(ok),radio(fromRadio){}
};
inline bool coordinates(double lat,double lon){return isfinite(lat)&&isfinite(lon)&&lat>=-90&&lat<=90&&lon>=-180&&lon<=180;}
inline int32_t signed24(const uint8_t* p){uint32_t v=(uint32_t(p[0])<<16)|(uint32_t(p[1])<<8)|p[2];return v&0x800000?int32_t(v|0xff000000):int32_t(v);}
inline int lppLength(uint8_t type){switch(type){
  case 0:case 1:case 102:case 104:case 120:case 142:return 1;
  case 2:case 3:case 101:case 103:case 115:case 116:case 117:case 121:case 125:case 128:case 132:return 2;
  case 100:case 118:case 130:case 131:case 133:return 4;
  case 135:return 3;
  case 113:case 134:return 6;
  case 136:return 9;default:return -1;}}
// Never scan arbitrary payload bytes for a GPS tag: walk the typed LPP fields.
inline bool telemetry(const uint8_t* data,size_t n,const uint8_t* self,uint32_t epoch,uint32_t received,Fix& fix){
  if(n<8||data[0]!=0x8b||memcmp(data+2,self,6))return false;
  Fix found;bool have=false;
  for(size_t i=8;i<n;){if(i+2>n)return false;uint8_t channel=data[i++],type=data[i++];int size=lppLength(type);
    if(size<0||i+size>n)return false;
    if(type==136&&channel==1){double lat=signed24(data+i)/10000.0,lon=signed24(data+i+3)/10000.0;
      if(!coordinates(lat,lon)||(lat==0&&lon==0))return false;found={lat,lon,epoch,received,true,true};have=true;}
    i+=size;
  }
  if(have)fix=found;return have;
}
inline bool fresh(const Fix& fix,uint32_t now){return fix.valid&&uint32_t(now-fix.received)<=15000;}
inline bool diagnosticNumber(const char* text,const char* key,uint32_t& value){
  const char* at=strstr(text,key);if(!at||(at!=text&&at[-1]!=' '))return false;at+=strlen(key);
  if(*at<'0'||*at>'9')return false;char* end=nullptr;unsigned long parsed=strtoul(at,&end,10);
  if(!end||(*end&&*end!=' ')||parsed>UINT32_MAX)return false;value=uint32_t(parsed);return true;
}
inline bool diagnostic(const char* text,bool& valid,uint32_t& age){
  uint32_t requested=0,enabled=0,fix=0;
  if(!diagnosticNumber(text,"req:",requested)||!diagnosticNumber(text,"en:",enabled)||!diagnosticNumber(text,"fix:",fix)||!strstr(text,"fa:"))return false;
  bool haveAge=diagnosticNumber(text,"fa:",age);valid=requested==1&&enabled==1&&fix==1&&haveAge&&age<=15000;return true;
}
inline double metres(const Fix& a,const Fix& b){double r=3.141592653589793/180,dl=(b.lat-a.lat)*r,dn=(b.lon-a.lon)*r;double h=sin(dl/2)*sin(dl/2)+cos(a.lat*r)*cos(b.lat*r)*sin(dn/2)*sin(dn/2);return 12742000*asin(sqrt(fmin(1.0,fmax(0.0,h))));}
struct Breadcrumb {
  Fix anchor;bool initialized=false,moving=false,sent=false,immediate=false;
  uint32_t movedAt=0,sentAt=0;
  void reset(){*this=Breadcrumb{};}
  void observe(const Fix& fix,uint32_t now){
    if(!fresh(fix,now))return;
    if(!initialized){anchor=fix;initialized=true;movedAt=now;immediate=true;return;}
    if(metres(anchor,fix)>15.24){anchor=fix;movedAt=now;if(!moving)immediate=true;moving=true;}
    if(moving&&uint32_t(now-movedAt)>=120000)moving=false;
  }
  bool due(uint32_t now)const{return initialized&&(immediate||!sent||uint32_t(now-sentAt)>=(moving?60000u:1800000u));}
  void dispatched(uint32_t now){sent=true;sentAt=now;immediate=false;}
};
inline bool selfTest(){
  bool live=false;uint32_t age=0;
  if(!diagnostic("req:1 en:1 ub:99 fix:1 fa:400 bc:1",live,age)||!live||age!=400)return false;
  if(!diagnostic("req:1 en:1 fix:0 fa:-",live,age)||live)return false;
  if(!diagnostic("req:1 en:1 fix:1 fa:15001",live,age)||live)return false;
  if(diagnostic("Unknown command",live,age))return false;
  uint8_t self[6]={1,2,3,4,5,6};uint8_t packet[26]={0x8b,0,1,2,3,4,5,6,1,116,1,144,1,104,100,1,136};
  auto put24=[](uint8_t* p,int32_t value){p[0]=uint32_t(value)>>16;p[1]=uint32_t(value)>>8;p[2]=value;};
  put24(packet+17,10000);put24(packet+20,20000);
  Fix fix;if(!telemetry(packet,sizeof(packet),self,1795737600,1000,fix)||fabs(fix.lat-1.0)>0.00001||fabs(fix.lon-2.0)>0.00001)return false;
  if(telemetry(packet,sizeof(packet)-1,self,0,0,fix))return false;
  packet[2]=99;if(telemetry(packet,sizeof(packet),self,0,0,fix))return false;packet[2]=1;
  packet[9]=250;if(telemetry(packet,sizeof(packet),self,0,0,fix))return false;packet[9]=116;
  if(!fresh(fix,16000)||fresh(fix,16001))return false;
  Breadcrumb policy;Fix position{1.0,2.0,1795737600,1000,true,true};policy.observe(position,1000);
  if(!policy.due(1000)||policy.moving)return false;policy.dispatched(1000);
  if(policy.due(1800999)||!policy.due(1801000))return false;
  position.lat+=0.0001;position.received=1500;policy.observe(position,1500);
  if(policy.moving||policy.due(1500))return false;
  position.lat+=0.0001;position.received=2000;policy.observe(position,2000);
  if(!policy.moving||!policy.due(2000))return false;policy.dispatched(2000);
  if(policy.due(61999)||!policy.due(62000))return false;
  position.received=122000;policy.observe(position,122000);
  if(policy.moving||policy.due(122000)||!policy.due(1802000))return false;
  policy.reset();position.received=0xfffff000u;policy.observe(position,position.received);policy.dispatched(position.received);
  return !policy.due(0x1000u)&&policy.due(uint32_t(0xfffff000u+1800000u));
}
}
