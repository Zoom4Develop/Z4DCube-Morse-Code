Import("env")
import os, shutil

def merge(source, target, env):
    out_dir = os.path.join(env.subst("$PROJECT_DIR"), "dist")
    os.makedirs(out_dir, exist_ok=True)
    out = os.path.join(out_dir, "Z4DCubeMorse_" + env.subst("$PIOENV") + ".bin")
    parts = []
    for off, img in env.get("FLASH_EXTRA_IMAGES", []):
        parts += [off, '"%s"' % env.subst(img)]
    parts += [env.subst("$ESP32_APP_OFFSET") or "0x10000", '"%s"' % env.subst("$BUILD_DIR/${PROGNAME}.bin")]
    tool = env.subst("$OBJCOPY")
    run = '"$PYTHONEXE" "%s"' % tool if tool.endswith(".py") else '"%s"' % tool
    env.Execute('%s --chip %s merge_bin -o "%s" %s' % (run, env.BoardConfig().get("build.mcu"), out, " ".join(parts)))
    web = os.path.join(env.subst("$PROJECT_DIR"), "flasher", "firmware")
    os.makedirs(web, exist_ok=True)
    shutil.copy(out, web)
    name = "Z4DCubeMorse_" + env.subst("$PIOENV")
    dest = os.path.join(env.subst("$PROJECT_DIR"), "build", name)
    os.makedirs(dest, exist_ok=True)
    shutil.copy(out, os.path.join(dest, name + "_factory.bin"))
    shutil.copy(env.subst("$BUILD_DIR/${PROGNAME}.bin"), os.path.join(dest, name + "_app.bin"))
    for n in ("bootloader.bin", "partitions.bin"):
        src = env.subst("$BUILD_DIR/" + n)
        if os.path.exists(src):
            shutil.copy(src, dest)

env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge)
