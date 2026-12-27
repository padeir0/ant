CC ?= cc
CFLAGS ?= -O3 -Wall -Wextra -Werror -pedantic -Wconversion -Wstrict-prototypes
FLAGS = -std=c99 -ffp-contract=off
HEADERS = $(wildcard src/*.h src/alloc/*.h cmd/*.h)
EMCC ?= emcc
all: ant antquery
ant: cmd/ant.c $(HEADERS)
	$(CC) $(CFLAGS) $(FLAGS) -pthread $< -lm -o $@
antquery: cmd/antquery.c $(HEADERS)
	$(CC) $(CFLAGS) $(FLAGS) $< -lm -o $@
assets: ant
	node tools/embed-assets.js
web/engine.js: cmd/antWasm.c $(HEADERS)
	$(EMCC) --no-entry -std=c99 -O3 -ffp-contract=off $< -sMODULARIZE=1 -sEXPORT_NAME=createAntModule -sSINGLE_FILE=1 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=2097152 -sEXPORTED_RUNTIME_METHODS=ccall -o $@
wasm: assets web/engine.js
dist: wasm
	mkdir -p dist/web
	cp index.html sandbox.html campaign.html maps.html tutorial.html .nojekyll dist/
	cp web/style.css web/app.js web/i18n.js web/workspace.js web/debugger.js web/map.js web/docs.js web/assets.js web/engine.js web/tutorial.css web/tutorial.js web/tutorial-lessons.js web/tutorial-demo.js dist/web/
serve: all
	./ant serve
test: all assets
	sh tests/run_portable_tests
	sh tests/integration.sh
	sh tests/competition.sh
	sh tests/tune.sh
	node tests/assets.js
	node tests/web-model.js
	node tests/workspace.js
	node tests/debugger.js
	node tests/tutorial.js
	node tests/i18n.js
	node tests/campaign-navigation.js
clean:
	rm -f ant antquery web/engine.js
	rm -rf dist
.PHONY: all assets wasm dist serve test clean
