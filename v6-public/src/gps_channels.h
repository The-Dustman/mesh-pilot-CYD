#pragma once
// CYD fork addition: independent, radio-bound GPS destinations. MIT licensed.
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace gps_channels {
static const uint8_t UNASSIGNED=255;
static const size_t WIRE_SIZE=106;
struct View {
  uint8_t slot;const char* name;const uint8_t* radio;const uint8_t* fingerprint;bool available;
  View(uint8_t s=UNASSIGNED,const char* n=nullptr,const uint8_t* r=nullptr,const uint8_t* f=nullptr,bool a=false):slot(s),name(n),radio(r),fingerprint(f),available(a){}
};
inline bool nonzero(const uint8_t* p,size_t n){if(!p)return false;for(size_t i=0;i<n;i++)if(p[i])return true;return false;}
inline bool validName(const char* p){if(!p||!*p)return false;for(size_t i=0;i<=32;i++)if(!p[i])return true;return false;}
inline bool usable(const View& v){return v.available&&v.slot<40&&validName(v.name)&&nonzero(v.radio,32)&&nonzero(v.fingerprint,32);}
inline bool channelReply(const uint8_t* data,size_t n,uint8_t requested,char name[33],uint8_t key[16]){
  if(!data||n<50||data[0]!=18||data[1]!=requested||requested>=40)return false;
  memcpy(name,data+2,32);name[32]=0;memcpy(key,data+34,16);return validName(name);
}
struct Selection {
  uint8_t slot=UNASSIGNED;char name[33]={};uint8_t radio[32]={},fingerprint[32]={};
  bool assigned()const{return slot<40;}
  void clear(){*this=Selection{};}
  bool choose(const View& v){
    if(!usable(v))return false;
    clear();slot=v.slot;memcpy(name,v.name,strlen(v.name));memcpy(radio,v.radio,32);memcpy(fingerprint,v.fingerprint,32);return true;
  }
  bool matches(const View& v)const{return assigned()&&usable(v)&&slot==v.slot&&!strcmp(name,v.name)&&!memcmp(radio,v.radio,32)&&!memcmp(fingerprint,v.fingerprint,32);}
};
inline uint32_t checksum(const uint8_t* p,size_t n){uint32_t h=2166136261u;for(size_t i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
inline bool encode(const Selection& selected,uint8_t* out,size_t n){
  if(!out||n!=WIRE_SIZE)return false;
  if(selected.assigned()&&(!validName(selected.name)||!nonzero(selected.radio,32)||!nonzero(selected.fingerprint,32)))return false;
  if(!selected.assigned()&&selected.slot!=UNASSIGNED)return false;
  memset(out,0,n);memcpy(out,"GCS1",4);out[4]=selected.slot;
  if(selected.assigned()){memcpy(out+5,selected.radio,32);memcpy(out+37,selected.name,33);memcpy(out+70,selected.fingerprint,32);}
  uint32_t sum=checksum(out,102);for(int i=0;i<4;i++)out[102+i]=sum>>(8*i);return true;
}
inline bool decode(const uint8_t* data,size_t n,Selection& out){
  out.clear();if(!data||n!=WIRE_SIZE||memcmp(data,"GCS1",4))return false;
  uint32_t sum=0;for(int i=0;i<4;i++)sum|=uint32_t(data[102+i])<<(8*i);if(checksum(data,102)!=sum)return false;
  if(data[4]==UNASSIGNED)return !nonzero(data+5,97);
  if(data[4]>=40||!data[37]||data[69]!=0||!nonzero(data+5,32)||!nonzero(data+70,32))return false;
  out.slot=data[4];memcpy(out.radio,data+5,32);memcpy(out.name,data+37,33);memcpy(out.fingerprint,data+70,32);return true;
}
struct Mode {
  Selection selected;bool enabled=false;
  void disable(){enabled=false;}
  bool enable(const View& v){enabled=selected.matches(v);return enabled;}
  bool guard(const View& v){if(!selected.matches(v))disable();return enabled;}
  bool restore(const uint8_t* data,size_t n){disable();return decode(data,n,selected);}
};
inline bool selfTest(){
  uint8_t radio[32]={1},key[32]={2};View channel(3,"Example",radio,key,true);Mode a,b;
  if(a.enabled||b.enabled||a.selected.assigned()||a.enable(channel))return false;
  if(!a.selected.choose(channel)||!a.enable(channel)||b.selected.assigned())return false;
  uint8_t wire[WIRE_SIZE];if(!encode(a.selected,wire,sizeof(wire)))return false;
  Mode reboot;if(!reboot.restore(wire,sizeof(wire))||reboot.enabled||!reboot.selected.matches(channel))return false;
  if(!reboot.enable(channel))return false;View changed(3,"Renamed",radio,key,true);
  if(reboot.guard(changed)||reboot.enabled||reboot.enable(changed))return false;
  wire[10]^=1;if(reboot.restore(wire,sizeof(wire))||reboot.enabled||reboot.selected.assigned())return false;
  return true;
}
}
