#include "display_tools.h"
#include <cstdio>
int main(){bool ok=display_tools::selfTest();std::puts(ok?"Display scaling boundaries passed":"Display scaling FAILED");return ok?0:1;}
