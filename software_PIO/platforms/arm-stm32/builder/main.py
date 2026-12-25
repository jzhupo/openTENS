import sys
from os.path import basename, isdir, join
from os.path import expanduser

from SCons.Script import (ARGUMENTS, COMMAND_LINE_TARGETS, AlwaysBuild,
                          Builder, Default, DefaultEnvironment)


env = DefaultEnvironment()
platform = env.PioPlatform()
board = env.BoardConfig()

frameworks = env.get("PIOFRAMEWORK", [])
assert "stm32cube" in frameworks, "This platform only supports the stm32cube framework"

compiler = "armclang"
if compiler == "armclang":
    # ARM Compiler 6 (armclang): EIDE toolchain at ~/.eide/tools/armclang_v6_cracked
    default_ac6_dir = join(expanduser("~"), ".eide", "tools", "armclang_v6_cracked")
    ac6_dir = board.get("build.armclang_path", default_ac6_dir)
    ac6_bin = join(ac6_dir, "bin")
    if not isdir(ac6_bin):
        sys.stderr.write("Error: armclang not found at: %s\n" % ac6_bin)
        env.Exit(1)
    env.PrependENVPath("PATH", ac6_bin)
elif compiler == "armcc":
    # ARM Compiler 5 (armcc v5): EIDE toolchain at ~/.eide/tools/armcc_v5_cracked
    default_ac5_dir = join(expanduser("~"), ".eide", "tools", "armcc_v5_cracked")
    ac5_dir = board.get("build.armcc_path", default_ac5_dir)
    ac5_bin = join(ac5_dir, "bin64")
    if not isdir(ac5_bin):
        sys.stderr.write("Error: armcc v5 not found at: %s\n" % ac5_bin)
        env.Exit(1)
    env.PrependENVPath("PATH", ac5_bin)

if compiler == "armclang":
    env.Replace(
        AR="armar",
        AS=compiler,
        CC=compiler,
        CXX=compiler,
        LINK="armlink",
        OBJCOPY="fromelf",
        RANLIBCOM="",
        SIZETOOL="fromelf",

        ARFLAGS=["-r"],
        LIBDIRPREFIX="--userlibpath=",
        LIBLINKPREFIX="",

        # fromelf -z output adaptation
        SIZEPROGREGEXP=r"^(?!.*ROM Totals for)(\d+)\s+\d+\s+(\d+)\s+(\d+)\s+\d+\s+\d+\s+.*\.elf$",
        SIZEDATAREGEXP=r"^(?!.*ROM Totals for)\d+\s+\d+\s+\d+\s+(\d+)\s+(\d+)\s+\d+\s+.*\.elf$",
        SIZECHECKCMD=["$SIZETOOL", "-z", "$SOURCES"],
        SIZEPRINTCMD='"$SIZETOOL" -z $SOURCES',

        PROGSUFFIX=".elf"
    )

# Allow user to override via pre:script
if env.get("PROGNAME", "program") == "program":
    env.Replace(PROGNAME="firmware")

if compiler == "armclang":
    env.Append(
        BUILDERS=dict(
            ElfToBin=Builder(
                action=env.VerboseAction(" ".join([
                    "$OBJCOPY",
                    "--bin",
                    "--output",
                    "$TARGET",
                    "$SOURCES"
                ]), "Building $TARGET"),
                suffix=".bin"
            ),
            ElfToHex=Builder(
                action=env.VerboseAction(" ".join([
                    "$OBJCOPY",
                    "--i32combined",
                    "--output",
                    "$TARGET",
                    "$SOURCES"
                ]), "Building $TARGET"),
                suffix=".hex"
            )
        )
    )

#
# Target: Build executable and linkable firmware
#

target_elf = None
if "nobuild" in COMMAND_LINE_TARGETS:
    target_elf = join("$BUILD_DIR", "${PROGNAME}.elf")
    target_firm = join("$BUILD_DIR", "${PROGNAME}.bin")
else:
    target_elf = env.BuildProgram()
    target_firm = env.ElfToBin(join("$BUILD_DIR", "${PROGNAME}"), target_elf)

    env.Depends(target_firm, "checkprogsize")

AlwaysBuild(env.Alias("nobuild", target_firm))
target_buildprog = env.Alias("buildprog", target_firm, target_firm)

#
# Target: Print binary size
#

target_size = env.Alias(
    "size", target_elf,
    env.VerboseAction("$SIZEPRINTCMD", "Calculating size $SOURCE"))
AlwaysBuild(target_size)

#
# Target: Upload by default .bin file
#

upload_protocol = env.subst("$UPLOAD_PROTOCOL")
debug_tools = board.get("debug.tools", {})
upload_source = target_firm
upload_actions = []

if False:
	pass

elif upload_protocol == "serial":
    def __configure_upload_port(env):
        return env.subst("$UPLOAD_PORT")

    env.Replace(
        __configure_upload_port=__configure_upload_port,
        UPLOADER='"%s"' % join(
            platform.get_package_dir("tool-stm32flash") or "", "stm32flash"),
        UPLOADERFLAGS=[
            "-g", board.get("upload.offset_address", "0x08000000"),
            "-b", env.subst("$UPLOAD_SPEED") or "115200", "-w"
        ],
        UPLOADCMD='$UPLOADER $UPLOADERFLAGS "$SOURCE" "${__configure_upload_port(__env__)}"'
    )

    upload_actions = [
        env.VerboseAction(env.AutodetectUploadPort, "Looking for upload port..."),
        env.VerboseAction("$UPLOADCMD", "Uploading $SOURCE")
    ]

# custom upload tool
elif upload_protocol == "custom":
    upload_actions = [env.VerboseAction("$UPLOADCMD", "Uploading $SOURCE")]

else:
    sys.stderr.write("Warning! Unknown upload protocol %s\n" % upload_protocol)

AlwaysBuild(env.Alias("upload", upload_source, upload_actions))

#
# Default targets
#

Default([target_buildprog, target_size])
