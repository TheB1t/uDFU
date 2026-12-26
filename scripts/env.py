# Copyright (c) 2026 TheB1t
# SPDX-License-Identifier: MIT

from os.path import isfile, join

Import("env")

# Paths start from this file, uDFU can be a submodule.
root = Dir("..").srcnode().abspath
env.Append(CPPPATH=[join(root, "src"), join(root, "include")])

board = env.BoardConfig()
mcu = board.get("build.mcu")

# CMSIS headers for libusb_stm32.
packages = ["framework-cmsis", "framework-cmsis-" + mcu[:7]]
dirs = [env.PioPlatform().get_package_dir(name) for name in packages]
if None in dirs:
    print("uDFU: add platformio/%s and platformio/%s to platform_packages" % tuple(packages))
    env.Exit(1)
env.Append(
    CPPPATH=[join(dirs[0], "CMSIS", "Core", "Include"), join(dirs[1], "Include")],
    CPPDEFINES=[mcu[:7].upper() + "xx", "USBD_ASM_DRIVER", "USBD_SOF_DISABLED"],
)

# The linker script of the chip: stm32f072rbt6 with 128 KB takes chips/stm32f072xb.ld.
# The flash size comes from upload.maximum_size of the board.
# board_build.ldscript in platformio.ini has priority.
FLASH_LETTERS = {
    16: "4", 32: "6", 64: "8", 128: "b", 256: "c", 384: "d", 512: "e", 768: "f", 1024: "g",
}

script = board.get("build.ldscript", "")
if not script:
    size = board.get("upload.maximum_size") // 1024
    name = mcu[:9] + "x" + FLASH_LETTERS.get(size, "?")
    script = join(root, "chips", name + ".ld")
    if not isfile(script):
        print("uDFU: no %s, add it or set board_build.ldscript" % script)
        env.Exit(1)
    board.update("build.ldscript", script)
    env.Replace(LDSCRIPT_PATH=script)

env.Append(LIBPATH=[root])

# Link again when the layout changes.
env.Depends("$BUILD_DIR/firmware.elf",
            [join(env.subst("$PROJECT_DIR"), script), join(root, "udfu.ld")])

# For clangd: pio run -t compiledb
env.Replace(COMPILATIONDB_INCLUDE_TOOLCHAIN=True)
