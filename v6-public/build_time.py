Import("env")
import time
import os
from pathlib import Path

# Changing a global compiler definition rebuilt every dependency each time.
# A generated header makes only the application depend on the build timestamp.
stamp = Path(env.subst("$BUILD_DIR")) / "build_stamp.h"
stamp.parent.mkdir(parents=True, exist_ok=True)
stamp.write_text("#pragma once\n#define BUILD_UNIX_TIME %du\n" % int(os.environ.get("SOURCE_DATE_EPOCH", time.time())), encoding="ascii")
env.Append(CPPPATH=[str(stamp.parent)])

# Do not embed a contributor's workstation paths in new objects or diagnostics.
for root, replacement in ((Path.home(), "/toolchain"), (Path(env.subst("$PROJECT_DIR")).resolve(), "/source")):
    for prefix in sorted({str(root), root.as_posix()}):
        env.Append(CCFLAGS=["-ffile-prefix-map=" + prefix + "=" + replacement])
