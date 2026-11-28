#include "gps_channels.h"
#include <cassert>
#include <cstdio>

using namespace gps_channels;
static void destinations(){
  uint8_t radio[32]={1},first[32]={2},second[32]={3};
  View alpha(0,"Alpha",radio,first,true),beta(7,"Beta",radio,second,true);
  Mode crumbs,drive;
  assert(!crumbs.selected.assigned()&&!drive.selected.assigned());
  assert(!crumbs.enabled&&!drive.enabled&&!crumbs.enable(alpha));
  assert(crumbs.selected.choose(alpha));
  assert(!crumbs.enabled&&!drive.selected.assigned());
  assert(drive.selected.choose(beta)&&!drive.enabled);
  assert(crumbs.enable(alpha)&&!drive.enabled);
  assert(drive.enable(beta));
  crumbs.disable();assert(!crumbs.enabled&&drive.enabled);
  // A user may deliberately select the same channel for both modes.
  assert(drive.selected.choose(alpha)&&drive.selected.matches(alpha));
}
static void persistence(){
  uint8_t radio[32]={1},key[32]={2};View channel(39,"Saved channel",radio,key,true);
  Mode before;assert(before.selected.choose(channel)&&before.enable(channel));
  uint8_t wire[WIRE_SIZE];assert(encode(before.selected,wire,sizeof(wire)));
  Mode after;after.enabled=true;
  assert(after.restore(wire,sizeof(wire))&&!after.enabled&&after.selected.matches(channel));
  assert(after.enable(channel));after.disable();assert(after.selected.matches(channel));
  // Persisting "unassigned" must erase the previous binding and never arm it.
  Selection empty;assert(encode(empty,wire,sizeof(wire)));
  assert(after.restore(wire,sizeof(wire))&&!after.enabled&&!after.selected.assigned());
}
static void changes(){
  uint8_t radio[32]={1},otherRadio[32]={9},key[32]={2},otherKey[32]={8};
  View original(2,"Selected",radio,key,true);
  View invalid[]={View(),View(2,"",radio,key,true),View(2,"Selected",radio,key,false),
    View(3,"Selected",radio,key,true),View(2,"Renamed",radio,key,true),
    View(2,"Selected",otherRadio,key,true),View(2,"Selected",radio,otherKey,true)};
  for(const auto& changed:invalid){
    Mode mode;assert(mode.selected.choose(original)&&mode.enable(original));
    assert(!mode.guard(changed)&&!mode.enabled&&!mode.enable(changed));
    // A channel returning later must not silently resume stopped sharing.
    assert(!mode.guard(original));
    assert(mode.enable(original)); // a fresh explicit opt-in is permitted
  }
}
static void corruptRecords(){
  uint8_t radio[32]={1},key[32]={2};View v(0,"Channel",radio,key,true);Selection selected;
  assert(selected.choose(v));uint8_t saved[WIRE_SIZE];assert(encode(selected,saved,sizeof(saved)));
  for(size_t i=0;i<WIRE_SIZE;i++){
    uint8_t broken[WIRE_SIZE];memcpy(broken,saved,WIRE_SIZE);broken[i]^=1;
    Mode mode;mode.enabled=true;mode.selected=selected;
    assert(!mode.restore(broken,sizeof(broken))&&!mode.enabled&&!mode.selected.assigned());
  }
  for(size_t size=0;size<WIRE_SIZE;size++){Mode mode;assert(!mode.restore(saved,size)&&!mode.enabled&&!mode.selected.assigned());}
  Mode mode;assert(!mode.restore(nullptr,WIRE_SIZE));
  char longName[34];memset(longName,'a',33);longName[33]=0;
  assert(!selected.choose(View(0,longName,radio,key,true)));
  char maxName[33];memset(maxName,'b',32);maxName[32]=0;
  assert(selected.choose(View(0,maxName,radio,key,true)));
  assert(encode(selected,saved,sizeof(saved))&&mode.restore(saved,sizeof(saved))&&!mode.enabled);
}
static void liveRadioReply(){
  uint8_t frame[50]={18,4};memcpy(frame+2,"Live channel",12);for(int i=0;i<16;i++)frame[34+i]=i;
  char name[33];uint8_t key[16];
  assert(channelReply(frame,sizeof(frame),4,name,key)&&!strcmp(name,"Live channel")&&key[15]==15);
  for(size_t n=0;n<50;n++)assert(!channelReply(frame,n,4,name,key));
  assert(!channelReply(frame,sizeof(frame),3,name,key));
  frame[0]=1;assert(!channelReply(frame,sizeof(frame),4,name,key));frame[0]=18;
  memset(frame+2,0,32);assert(!channelReply(frame,sizeof(frame),4,name,key));
  frame[1]=40;assert(!channelReply(frame,sizeof(frame),40,name,key));
}
int main(){destinations();persistence();changes();corruptRecords();liveRadioReply();assert(selfTest());std::puts("GPS destinations: independent selection, reboot-off persistence, changed/missing-channel guards and live reply validation passed");}
