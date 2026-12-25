# Tests on a PC. The programs for the console are built in app/ and plugin/ (docs/BUILD.md).
CC ?= gcc
PYTHON ?= $(shell python3 -c "print('python3')" 2>/dev/null || echo python)
CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Wpedantic -Werror
.PHONY: test
test:
	@mkdir -p build
	$(CC) $(CFLAGS) -Iinclude src/fontrule.c tests/test_fontrule.c -o build/test_fontrule
	./build/test_fontrule
	$(CC) $(CFLAGS) -Iinclude src/fontrule.c src/fontrule_ex.c tests/test_fontrule_ex.c -o build/test_fontrule_ex
	./build/test_fontrule_ex
	$(CC) -std=gnu11 -O1 -w -fno-strict-aliasing -Itests/stub3ds -Iinclude tests/test_plugin_apply.c src/fontrule.c src/fontrule_ex.c -o build/test_plugin_apply
	./build/test_plugin_apply
	$(CC) $(CFLAGS) -Iinclude tests/test_savefile.c -o build/test_savefile
	cd build && ./test_savefile
	$(CC) $(CFLAGS) app/source/uitext.c tests/test_uitext.c -o build/test_uitext
	./build/test_uitext
	$(CC) $(CFLAGS) app/source/fixlib.c tests/test_fixlib.c -o build/test_fixlib
	./build/test_fixlib
	$(CC) $(CFLAGS) app/source/fontmake.c tests/fontmake_cli.c -o build/fontmake_cli
	$(PYTHON) -I tests/test_fontmake.py build/fontmake_cli
	$(PYTHON) -I tests/test_cfnt.py
	$(PYTHON) -I tests/test_mk3gx.py
