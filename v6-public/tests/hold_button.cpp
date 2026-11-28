#include "hold_button.h"
#include <cassert>
#include <cstdio>
int main(){
  HoldButton button;
  assert(!button.update(false,0));
  assert(!button.update(true,1));
  assert(!button.update(true,10000));
  assert(button.update(true,10001));
  assert(!button.update(true,20001));
  assert(!button.update(false,20002));
  assert(!button.update(true,21000));
  assert(!button.update(false,25000));
  assert(!button.update(true,26000));
  assert(!button.update(true,35000));
  assert(button.update(true,36000));
  HoldButton wrap;
  assert(!wrap.update(true,0xfffffff0u));
  assert(!wrap.update(true,uint32_t(0xfffffff0u+9999u)));
  assert(wrap.update(true,uint32_t(0xfffffff0u+10000u)));
  std::puts("BOOT hold: threshold, one-shot, release reset and timer wrap passed");
}
