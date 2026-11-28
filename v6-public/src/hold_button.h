#pragma once
#include <stdint.h>

class HoldButton {
  bool tracking_=false, fired_=false;
  uint32_t started_=0;
public:
  bool update(bool down,uint32_t now) {
    if(!down){tracking_=false;fired_=false;return false;}
    if(!tracking_){tracking_=true;started_=now;return false;}
    if(!fired_&&uint32_t(now-started_)>=10000u){fired_=true;return true;}
    return false;
  }
};
