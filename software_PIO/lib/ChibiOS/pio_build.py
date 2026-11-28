Import("env")
from pathlib import Path
import json

root = Path(env.subst('$PROJECT_DIR')) / 'lib' / 'ChibiOS'
board_name = env.subst('$BOARD').upper()
if 'OPENTENS_USE_STM32_CHIBIOS' in str(env.GetProjectOption('build_src_flags', '')):
	board_dir = root / 'config' / 'boards' / board_name
	config_dir = root / 'config' / 'demos' / ('HAL-' + board_name) / 'cfg'
	if not config_dir.is_dir() or not (board_dir / 'board.c').is_file():
		raise ValueError('Missing ChibiOS configuration or board: ' + board_name)

	env.PrependUnique(CPPPATH=[str(config_dir), str(board_dir)])
	# GCC driver options need LINKFLAGS; ordinary manifest flags use CCFLAGS.
	manifest = json.loads((root / 'library.json').read_text(encoding='utf-8'))
	env.AppendUnique(LINKFLAGS=manifest['build']['linkFlags'])
	env.BuildSources('$BUILD_DIR/chibios_board', str(board_dir), '+<board.c>')
