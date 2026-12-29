# needs: gcc, JDK 8-21, dalvik-exchange (dx), python3, zip; clang and lld for Windows and the web; the mingw-w64 headers and libraries for Windows; node for the tests
DX      ?= dalvik-exchange
CFLAGS  ?= -Os -std=gnu11 -Wall -Wextra -fwrapv -fno-strict-aliasing -ffunction-sections -fdata-sections -Wl,--gc-sections -s
JAVAC    = javac -nowarn -Xlint:none -encoding UTF-8 -source 8 -target 8 -g:none
B        = build
BOOT    := $(shell find boot -name '*.java')

all: $(B)/dexmite $(B)/counter.apk $(B)/snake.apk $(B)/bricks.apk
windows: $(B)/dexmite.exe
web: $(B)/dexmite.wasm

$(B)/boot.dex: $(BOOT)
	rm -rf $(B)/boot && mkdir -p $(B)/boot
	$(JAVAC) -bootclasspath $(B)/boot -d $(B)/boot $(BOOT)
	$(DX) --dex --core-library --min-sdk-version=26 --output=$@ $(B)/boot
$(B)/boot_dex.h: $(B)/boot.dex
	python3 -c "d=open('$<','rb').read();print('static const unsigned char boot_dex[] __attribute__((aligned(8)))={'+','.join(map(str,d))+'};')" > $@
$(B)/dexmite: src/dexmite.c $(B)/boot_dex.h
	$(CC) $(CFLAGS) -I$(B) $< -o $@ -lm
$(B)/dexmite.exe: src/dexmite.c $(B)/boot_dex.h
	clang --target=x86_64-w64-mingw32 -fuse-ld=lld $(CFLAGS) -I$(B) $< -o $@ -static -mwindows \
	  -Wl,--stack,16777216 -Wl,--no-insert-timestamp -lgdi32 -lshell32
$(B)/dexmite.wasm: web/web.c web/libc/libc.h src/dexmite.c $(B)/boot_dex.h
	clang --target=wasm32 -Os -std=gnu11 -Wall -Wextra -fwrapv -fno-strict-aliasing -fno-builtin -mbulk-memory -nostdlib -Iweb/libc -I$(B) $< -o $@ \
	  -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=4194304 -Wl,--stack-first
# Copies the web build and the demos into site/.
site: web all
	cp $(B)/dexmite.wasm site/
	python3 web/embed.py site/demos.js $(B)/bricks.apk $(B)/snake.apk $(B)/counter.apk
# Demo APKs are bare: classes.dex only, unsigned, for Dexmite and not for a phone.
$(B)/%.apk: demo/%/*.java $(B)/boot.dex
	rm -rf $(B)/$* && mkdir -p $(B)/$*/c
	$(JAVAC) -bootclasspath $(B)/boot -d $(B)/$*/c demo/$*/*.java
	$(DX) --dex --output=$(B)/$*/classes.dex $(B)/$*/c
	rm -f $@ && cd $(B)/$* && zip -q9 ../$*.apk classes.dex
$(B)/t/t.dex: test/Conformance.java
	rm -rf $(B)/t && mkdir -p $(B)/t/c
	$(JAVAC) -d $(B)/t/c $<
	$(DX) --dex --min-sdk-version=26 --output=$@ $(B)/t/c
	java -Dfile.encoding=UTF-8 -Dstdout.encoding=UTF-8 -cp $(B)/t/c Conformance > $(B)/t/jvm.txt
test: all web $(B)/t/t.dex
	python3 test/architecture.py
	$(B)/dexmite $(B)/t/t.dex --stats > $(B)/t/dexmite.txt
	diff $(B)/t/jvm.txt $(B)/t/dexmite.txt && echo "conformance output matches the JVM"
	python3 test/ui.py $(B)/dexmite $(B)
	node test/web.mjs $(B)/dexmite.wasm $(B) $(B)/t/t.dex $(B)/t/jvm.txt
clean:
	rm -rf $(B)
.PHONY: all windows web site test clean
