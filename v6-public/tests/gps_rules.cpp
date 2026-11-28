#include "gps_tools.h"
#include <cstdio>
int main(){
  bool ok=gps_tools::selfTest();
  std::puts(ok?"GPS telemetry, diagnostics, movement timing and rollover passed":"GPS rules FAILED");
  return ok?0:1;
}
