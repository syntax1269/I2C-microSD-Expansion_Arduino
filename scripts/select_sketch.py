"""Stage the sketch selected by `custom_sketch` into src/ for PlatformIO.

PlatformIO only accepts `src_dir` in [platformio], so a shared project cannot
give each env its own source directory. Instead this pre-script copies the
chosen .ino into src/ (where PlatformIO converts it) before the build, and
removes any previously staged sketch when an env has no `custom_sketch`.
"""

import os
import shutil

Import("env")

STAGED = os.path.join(env["PROJECT_DIR"], "src", "_selected_sketch.ino")
sketch = env.GetProjectOption("custom_sketch", "")

if not sketch:
    if os.path.exists(STAGED):
        os.remove(STAGED)
else:
    folder = os.path.join(env["PROJECT_DIR"], sketch)
    if not os.path.isdir(folder):
        raise RuntimeError("custom_sketch folder not found: %s" % folder)

    candidates = sorted(f for f in os.listdir(folder) if f.endswith(".ino"))
    if not candidates:
        raise RuntimeError("no .ino in custom_sketch folder: %s" % folder)

    preferred = os.path.basename(folder.rstrip(os.sep)) + ".ino"
    name = preferred if preferred in candidates else candidates[0]
    shutil.copyfile(os.path.join(folder, name), STAGED)
    print("[select_sketch] %s -> %s" % (os.path.join(sketch, name),
                                        os.path.relpath(STAGED, env["PROJECT_DIR"])))
