#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// Passive metadata only: no decrypted text, radio commands or channel keys.
namespace activity {
struct Frame {
  uint32_t id=0,at=0;
  uint16_t bytes=0;
  int8_t rssi=0,snr=0;
  uint8_t type=0,route=0,version=0,count=0,width=0,path[64]{};
  bool valid=false;
};
inline bool parse(const uint8_t* raw,size_t n,Frame& f){
  f.valid=false;f.count=f.width=0;memset(f.path,0,sizeof(f.path));
  f.bytes=n>65535?65535:uint16_t(n);if(!raw||!n)return false;
  f.route=raw[0]&3;f.type=(raw[0]>>2)&15;f.version=raw[0]>>6;
  if(f.version)return false;
  size_t field=(f.route==0||f.route==3)?5:1;if(field>=n)return false;
  uint8_t count=raw[field]&63,width=(raw[field]>>6)+1;
  size_t length=size_t(count)*width;
  if(width>3||length>sizeof(f.path)||field+1+length>=n)return false;
  f.count=count;f.width=width;memcpy(f.path,raw+field+1,length);f.valid=true;return true;
}
inline bool flood(const Frame& f){return f.route==0||f.route==1;}
inline const char* typeName(uint8_t type){
  static const char* names[]={"Request","Response","Direct text","Acknowledgement","Advert","Channel text","Channel data","Anonymous request","Path reply","Trace","Multipart","Control"};
  return type<12?names[type]:type==15?"Custom data":"Unknown type";
}
template<size_t N> struct Ring {
  Frame items[N];size_t size=0,head=0;uint32_t next=0;
  void clear(){size=head=0;next=0;}
  void add(Frame f){f.id=++next;items[head]=f;head=(head+1)%N;if(size<N)size++;}
  const Frame* newest(size_t offset) const {return offset<size?&items[(head+N-1-offset)%N]:nullptr;}
};
struct Hop {uint8_t hash[3]{},width=0;int8_t rssi=0,snr=0;uint8_t hops=0;};
struct Evidence {
  uint32_t timestamp=0,firstDelay=0;uint16_t copies=0;uint8_t used=0;bool more=false;Hop heard[4];
};
inline void heard(Evidence& e,const uint8_t* hash,uint8_t width,int8_t rssi,int8_t snr,uint8_t hops,uint32_t delay){
  if(!hash||!width||width>3||!hops||size_t(hops)*width>64)return;
  if(!e.copies)e.firstDelay=delay;if(e.copies<65535)e.copies++;
  for(uint8_t i=0;i<e.used;i++)if(e.heard[i].width==width&&!memcmp(e.heard[i].hash,hash,width)){
    auto& h=e.heard[i];if(rssi>h.rssi)h.rssi=rssi;if(snr>h.snr)h.snr=snr;h.hops=hops;return;
  }
  if(e.used==4){e.more=true;return;}auto& h=e.heard[e.used++];memcpy(h.hash,hash,width);h.width=width;h.rssi=rssi;h.snr=snr;h.hops=hops;
}
inline void put32(uint8_t* p,uint32_t n){for(int i=0;i<4;i++)p[i]=uint8_t(n>>(8*i));}
inline uint32_t get32(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
inline void encode(const Evidence& e,uint8_t* p){
  memset(p,0,40);put32(p,e.timestamp);p[4]=uint8_t(e.copies);p[5]=uint8_t(e.copies>>8);p[6]=e.used;p[7]=e.more;put32(p+8,e.firstDelay);
  for(uint8_t i=0;i<e.used&&i<4;i++){const auto& h=e.heard[i];auto* q=p+12+i*7;memcpy(q,h.hash,3);q[3]=h.width;q[4]=uint8_t(h.rssi);q[5]=uint8_t(h.snr);q[6]=h.hops;}
}
inline bool decode(const uint8_t* p,size_t n,Evidence& e){
  if(n!=40||!get32(p)||!p[6]||p[6]>4||p[7]>1)return false;
  e={};e.timestamp=get32(p);e.copies=uint16_t(p[4])|(uint16_t(p[5])<<8);e.used=p[6];e.more=p[7];e.firstDelay=get32(p+8);
  if(e.copies<e.used)return false;
  for(uint8_t i=0;i<4;i++){
    const auto* q=p+12+i*7;if(i>=e.used){for(int j=0;j<7;j++)if(q[j])return false;continue;}
    auto& h=e.heard[i];if(!q[3]||q[3]>3||!q[6]||q[6]*q[3]>64)return false;
    memcpy(h.hash,q,3);h.width=q[3];h.rssi=int8_t(q[4]);h.snr=int8_t(q[5]);h.hops=q[6];
    for(int j=h.width;j<3;j++)if(h.hash[j])return false;
    for(int j=0;j<i;j++)if(e.heard[j].width==h.width&&!memcmp(e.heard[j].hash,h.hash,h.width))return false;
  }return true;
}
inline bool selfTest(){
  Frame f;uint8_t raw[]={0x15,2,0x21,0x34,9};
  if(!parse(raw,sizeof(raw),f)||!f.valid||f.count!=2||f.width!=1||f.path[1]!=0x34||!flood(f))return false;
  for(size_t n=0;n<sizeof(raw);n++){Frame truncated;if(parse(raw,n,truncated))return false;}
  uint8_t direct[]={0x16,0,1};if(!parse(direct,3,f)||flood(f)||f.count)return false;
  uint8_t transport[]={0x17,1,2,3,4,0x81,1,2,3,4};
  if(!parse(transport,10,f)||f.width!=3||f.count!=1||f.path[2]!=3)return false;
  transport[5]=0xc1;if(parse(transport,10,f))return false;transport[5]=0x96;if(parse(transport,10,f))return false;
  transport[0]|=0x40;if(parse(transport,10,f))return false;
  for(uint8_t route=0;route<4;route++)for(int encoded=0;encoded<256;encoded++){
    uint8_t packet[72]={};packet[0]=0x14|route;size_t field=(route==0||route==3)?5:1;packet[field]=encoded;
    size_t width=(encoded>>6)+1,length=(encoded&63)*width;Frame checked;
    if(parse(packet,sizeof(packet),checked)!=(width<=3&&length<=64))return false;
    if(width<=3&&length<=64&&parse(packet,field+1+length,checked))return false;
  }
  Ring<3> ring;for(int i=0;i<5;i++){f.at=i;ring.add(f);}if(ring.size!=3||ring.newest(0)->at!=4||ring.newest(2)->at!=2||ring.newest(3))return false;ring.clear();if(ring.size)return false;
  Evidence e;e.timestamp=42;uint8_t hash[3]={1,2,3};heard(e,hash,2,-105,8,2,250);heard(e,hash,2,-100,4,3,500);
  if(e.copies!=2||e.used!=1||e.firstDelay!=250||e.heard[0].rssi!=-100||e.heard[0].snr!=8)return false;
  for(int i=2;i<7;i++){hash[0]=i;heard(e,hash,2,-110,-4,4,1000);}if(e.used!=4||!e.more||e.copies!=7)return false;
  uint8_t bytes[40];encode(e,bytes);Evidence restored;if(!decode(bytes,40,restored)||restored.copies!=7||restored.heard[3].hash[0]!=4)return false;
  bytes[15]=4;if(decode(bytes,40,restored))return false;encode(e,bytes);bytes[6]=5;if(decode(bytes,40,restored))return false;
  e.copies=65535;heard(e,hash,2,-110,-4,4,1000);if(e.copies!=65535)return false;
  heard(e,nullptr,1,-100,4,1,1);heard(e,hash,4,-100,4,1,1);if(e.copies!=65535)return false;
  return true;
}
}
