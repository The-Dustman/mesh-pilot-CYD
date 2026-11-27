#include "activity_tools.h"
#include <stdio.h>
int main(){bool ok=activity::selfTest();puts(ok?"Passive activity and reception checks passed":"Passive activity checks FAILED");return ok?0:1;}
