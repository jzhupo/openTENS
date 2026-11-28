import os
Import("env")

# https://bellard.org/tcc
# https://savannah.nongnu.org/projects/tinycc

project_dir = env.subst("$PROJECT_DIR")
tinycc_dir = os.path.normpath(os.path.join(project_dir, "..", "..", "Tools", "TinyCC", "tcc.exe"))
pulse_dir = os.path.normpath(os.path.join(project_dir, "..", "..", "_Pulse"))

print("TinyCC:", tinycc_dir)

tcc_command = '"{}" -std=c11 -run tools/stm32_waveform.c "{}" ""'.format(tinycc_dir, pulse_dir)

env.AddCustomTarget(
	name="tinycc",
	dependencies=None,
	actions=[tcc_command],
	title="Build with TCC",
	description="使用 TinyCC 编译当前项目"
)
