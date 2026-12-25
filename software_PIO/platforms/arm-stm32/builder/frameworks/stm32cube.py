import os
import shutil
import sys

from SCons.Script import ARGUMENTS, DefaultEnvironment

env = DefaultEnvironment()
platform = env.PioPlatform()
board = env.BoardConfig()

MCU = board.get("build.mcu", "")
MCU_FAMILY = MCU[0:7]

FRAMEWORK_DIR = platform.get_package_dir("framework-stm32cube%s" % MCU[5:7])
assert os.path.isdir(FRAMEWORK_DIR), \
    "Error: framework-stm32cube%s package not found" % MCU[5:7]


def generate_hal_config_file():
    config_path = os.path.join(
        FRAMEWORK_DIR,
        "Drivers",
        MCU_FAMILY.upper() + "xx_HAL_Driver",
        "Inc",
    )

    conf_h_path = os.path.join(config_path, MCU_FAMILY + "xx_hal_conf.h")
    template_h_path = os.path.join(config_path, MCU_FAMILY + "xx_hal_conf_template.h")

    if board.get("build.stm32cube.custom_config_header", "no") == "yes":
        if os.path.isfile(conf_h_path):
            os.remove(conf_h_path)
    else:
        if os.path.isfile(conf_h_path):
            return

        if not os.path.isfile(template_h_path):
            sys.stderr.write(
                "Error: Cannot find peripheral template file to configure framework!\n"
            )
            env.Exit(1)

        shutil.copy(template_h_path, conf_h_path)


machine_flags = [
    "--target=arm-arm-none-eabi",
    "-mcpu=%s" % board.get("build.cpu"),
]

env.Append(
    ASFLAGS=machine_flags + [
        "-masm=auto",
        "-c",
        "-D__MICROLIB",
        "-g"
    ],

    CCFLAGS=machine_flags + [
        "-Oz",  # optimize for size
        "-ffunction-sections",  # place each function in its own section
        "-fdata-sections",
        "-funsigned-char",
        "-fno-short-enums",
        "-fshort-wchar",
        "-D__MICROLIB",
        "-gdwarf-3"
    ],

    CFLAGS=[
        "-std=c11"
    ],

    CPPDEFINES=[
        "USE_HAL_DRIVER",
        ("F_CPU", "$BOARD_F_CPU")
    ],

    CPPPATH=[
        "$PROJECT_SRC_DIR",
        "$PROJECT_INCLUDE_DIR",
        os.path.join(FRAMEWORK_DIR, "Drivers", "CMSIS", "Include"),
        os.path.join(
            FRAMEWORK_DIR,
            "Drivers",
            "CMSIS",
            "Device",
            "ST",
            MCU_FAMILY.upper() + "xx",
            "Include",
        ),
        os.path.join(
            FRAMEWORK_DIR,
            "Drivers",
            MCU_FAMILY.upper() + "xx_HAL_Driver",
            "Inc",
        ),
        os.path.join(
            FRAMEWORK_DIR,
            "Drivers",
            MCU_FAMILY.upper() + "xx_HAL_Driver",
            "Src",
        ),
    ],

    CXXFLAGS=[
        "-std=c++11",
        "-fno-rtti",
        "-fno-exceptions"
    ],

    LINKFLAGS=[
        "--cpu=%s" % board.get("build.cpu", "").replace("cortex-", "Cortex-"),
        "--library_type=microlib",
        "--strict",
        "--keep=*Handler",
        "--info=summarysizes",
        "--info=sizes",
        "--info=totals",
        "--map",
        "--symbols",
        "--list=${BUILD_DIR}/firmware.map"
    ],
)

#
# Linker requires the scatter file; armlink consumes it via --scatter
#

ldscript = board.get("build.ldscript", "")
if ldscript:
    if not os.path.isabs(ldscript):
        ldscript = os.path.join(platform.get_dir(), ldscript)
    env.Append(LINKFLAGS=["--scatter", ldscript])
    env.Replace(LDSCRIPT_PATH="")

#
# Target: Build HAL Library
#

libs = []

#
# Target: Build platform startup (armasm .s with RESET vector table)
#

# Unlike GCC (where the linker script's KEEP(*(.isr_vector)) forces archive
# member extraction), armlink never extracts an archive member that has no
# incoming reference; the RESET section would never be pulled from a .a and
# the scatter selector "no section to be FIRST" would fail. The startup
# object must therefore be compiled directly as a link member, exactly like
# Keil MDK project templates do (startup is never archived there).
#

if board.get("build.stm32cube.custom_system_setup", "no") == "no":
    env.BuildSources(
        os.path.join("$BUILD_DIR", "PlatformStartup"),
        os.path.join(platform.get_dir(), "startup"),
        src_filter=["+<*.s>"],
    )

#
# HAL libraries
#

def is_ll_only_build():
    for define in env.get("CPPDEFINES", []):
        if define == "USE_FULL_LL_DRIVER":
            return True
        if isinstance(define, (list, tuple)) and define[0] == "USE_FULL_LL_DRIVER":
            return True
    return False

if is_ll_only_build():
    env.BuildSources(
        os.path.join("$BUILD_DIR", "FrameworkHALDriver"),
        os.path.join(
            FRAMEWORK_DIR,
            "Drivers",
            MCU_FAMILY.upper() + "xx_HAL_Driver",
        ),
        src_filter="-<*> -<Inc> +<Src/%sxx_ll_*.c>" % MCU_FAMILY,
    )

else:
    # Generate a default stm32xxx_hal_conf.h
    generate_hal_config_file()

    env.BuildSources(
        os.path.join("$BUILD_DIR", "FrameworkHALDriver"),
        os.path.join(
            FRAMEWORK_DIR,
            "Drivers",
            MCU_FAMILY.upper() + "xx_HAL_Driver",
        ),
        src_filter="+<*> -<Src/*_template.c> -<Src/Legacy>",
    )

#
# CMSIS library
#

if board.get("build.stm32cube.custom_system_setup", "no") == "no":
    sources_path = os.path.join(
        FRAMEWORK_DIR,
        "Drivers",
        "CMSIS",
        "Device",
        "ST",
        MCU_FAMILY.upper() + "xx",
        "Source",
        "Templates",
    )

    libs.append(
        env.BuildLibrary(
            os.path.join("$BUILD_DIR", "FrameworkCMSISDevice"),
            sources_path,
            src_filter=[
                "-<*>",
                "+<%s>"
                % board.get(
                    "build.stm32cube.system_file", "system_%sxx.c" % MCU_FAMILY
                ),
            ],
        )
    )

env.Append(LIBS=libs)
