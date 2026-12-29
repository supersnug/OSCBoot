from pathlib import Path
import sys

Import("env")

root = Path(env.subst("$PROJECT_DIR"))
sys.path.insert(0, str(root / "scripts"))
import board_config  # noqa: E402
import generate_board_config  # noqa: E402
import reset_loader  # noqa: E402

stale = generate_board_config.stale()
if stale:
    sys.exit("Generated board files are out of date; run scripts/generate_board_config.py: "
             + ", ".join(path.name for path in stale))
board = board_config.load(env.subst("$BOARD"))
gd32 = env.GetProjectOption("custom_openosc_mcu", "") == "gd32h737"
if gd32:
    board = board_config.gd32h737(board)
    env.Replace(BOARD_F_CPU="400000000L")
    env.Append(CPPDEFINES=["OPENOSC_GD32H737"], LINKFLAGS=["-Wl,--defsym=__openosc_gd32h737=1"])
version = (root / "VERSION").read_text().strip()
env.Append(CPPDEFINES=[("OPENOSC_VERSION", '\\"' + version + '\\"')])
env.Append(CPPDEFINES=[("OPENOSC_BOARD", board.model)])
include_dirs = [
    "include", "vendor/cmsis", "vendor/hal/Inc", "vendor/fatfs",
]
if not gd32:
    include_dirs.extend(["vendor/usb/Core/Inc", "vendor/usb/Class/MSC/Inc"])
env.Append(CPPPATH=[str(root / path) for path in include_dirs])
env.Append(ASFLAGS=["-mfloat-abi=hard", "-mfpu=fpv5-d16"])
env.Append(CXXFLAGS=["-std=gnu++17", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics"])
env.Append(LINKFLAGS=["-flto", "-nostartfiles", "-mfloat-abi=hard", "-mfpu=fpv5-d16",
                      "--specs=nano.specs", "--specs=nosys.specs",
                      "-Wl,-Map," + env.subst("$BUILD_DIR/firmware.map")])
env.Append(LIBPATH=[str(root / "ld")], LIBS=["c", "gcc", "nosys"])
if gd32:
    # Use only the matching peripheral drivers. RCU, FMC and the USB stack are target-specific.
    env.BuildSources(env.subst("$BUILD_DIR/vendor/hal/Src"), str(root / "vendor/hal/Src"),
                     src_filter=["-<*>", "+<stm32h7xx_hal_gpio.c>", "+<stm32h7xx_hal_ltdc.c>",
                                 "+<stm32h7xx_hal_spi.c>", "+<stm32h7xx_hal_cortex.c>"])
else:
    for folder in ("vendor/hal/Src", "vendor/usb/Core/Src", "vendor/usb/Class/MSC/Src"):
        env.BuildSources(env.subst("$BUILD_DIR/") + folder, str(root / folder))
env.BuildSources(env.subst("$BUILD_DIR/vendor/fatfs"), str(root / "vendor/fatfs"),
                 src_filter=["+<ff.c>", "+<ffunicode.c>"])
loader_version = (root / "OSCBOOT_VERSION").read_text().strip()
env.Append(CPPDEFINES=[("OSCBOOT_VERSION", '\\"' + loader_version + '\\"')])
env.BoardConfig().update("upload.maximum_size", (256 if gd32 else 240) * 1024)

def stamp_loader(source, target, env):
    reset_loader.stamp_elf(Path(str(target[0])), board, gd32)


def package_loader(source, target, env):
    image = Path(str(target[0]))
    # Replace PlatformIO's flat intermediate: it spans protected sectors.
    reset_loader.build(image.with_suffix(".elf"), image, board, gd32)


def require_addressed_upload(source, target, env):
    sys.exit("Use the MCU-specific sparse HEX with an SWD programmer; firmware.bin is only the reset segment.")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.elf", stamp_loader)
env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", package_loader)
env.AddPreAction("upload", require_addressed_upload)
