#include "antenna_tools.h"
#include "bot_tools.h"
#include "clock_tools.h"
#include "diagnostics.h"
#include "discovery_tools.h"
#include "field_tools.h"
#include "gps_tools.h"
#include "gps_channels.h"
#include "protocol.h"
#include "reply_tools.h"
#include "scroll_tools.h"
#include "terminal_tools.h"
#include "text_render.h"
#include "touch_tools.h"
#include "weather_tools.h"
#include <cassert>
#include <cstdio>
int main(){
  assert(antenna::selfTest());assert(bot::selfTest());assert(clock_tools::selfTest());
  assert(diagnostics::selfTest());assert(discovery::selfTest());assert(field::selfTest());
  assert(gps_tools::selfTest());assert(gps_channels::selfTest());assert(protocol::selfTest());
  assert(reply_tools::selfTest());assert(scroll_tools::selfTest());assert(terminal_tools::selfTest());
  assert(text_render::selfTest());assert(touch_tools::selfTest());assert(weather::selfTest());
  std::puts("All portable core fixtures passed");
}
