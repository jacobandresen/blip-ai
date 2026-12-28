# Every test: here, where they must reach every line and branch; on an emulated C64; and built for index.html, which runs them too.
# Needs clang with LLVM's tools, cc65 and VICE.

SRC = test/test.c $(wildcard src/*.c)

test:
	mkdir -p target
	clang -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -fprofile-instr-generate=target/raw -fcoverage-mapping -Isrc -o target/test $(SRC)
	target/test
	llvm-profdata merge -o target/seen target/raw
	llvm-cov report target/test -instr-profile=target/seen src | grep -E '^TOTAL( +[0-9]+ +0 +100.00%){4}'
	cl65 -t c64 -Oirs -Cl -Isrc -o target/test.prg $(SRC)
	x64sc -default -console -warp -sounddev dummy -debugcart -limitcycles 2000000000 -autostart target/test.prg >target/c64.log
	clang --target=wasm32 -O2 -mbulk-memory -nostdlib -Wl,--no-entry,--export=promises,--allow-undefined -Dmain=promises -Isrc -o test/test.wasm $(SRC)

.PHONY: test
