.DEFAULT_GOAL := help

FAUSTRS ?= faust-rs
FAUSTPROBE ?= faustprobe
FAUST ?= faust
PYTHON ?= python3
NODE ?= node
CMAKE ?= cmake
WASMOPT ?= wasm-opt -O3 -imcbs 100000000 --enable-bulk-memory --enable-nontrapping-float-to-int --enable-sign-ext
PORT ?= 8099
JOBS ?= 6
# The folders of faust that have faust/gui/UI.h, faust/gui/meta.h and faust/dsp/dsp.h
FAUST_INC_DIR ?= $(shell $(FAUST) --includedir)
FAUST_ARCH_DIR ?= $(shell $(FAUST) --archdir)
# A checkout of DSP-Ports-JSFX at the commit of reference/UPSTREAM_COMMIT, for parity
DSPPORTS ?= build/tonewheel-jsfx

PAGES = console amplifier
LIBS = dsp/tonewheel.lib dsp/tonewheeltables.lib
JSFX = $(DSPPORTS)/Plugin Ports/LordOfTheRinks.jsfx
CPP = $(FAUSTRS) -lang cpp -double -i --timeout 0 -A "$(FAUST_ARCH_DIR)" -I "$(FAUST_INC_DIR)" -I dsp -a plugin/faust-class.cpp

.PHONY: help check check-lib lib-doc diagrams check-robust tables cpp web web-serve web-test iplug2 plugin plugin-test
.DELETE_ON_ERROR:

help:
	@printf '%s\n' \
	  'Faust Tonewheel: a tonewheel organ and its rotary speaker, the Faust port of Lord of the Rinks (JSFX) and setBfree' '' \
	  '  make check         The version, every program of dsp/ compiled, the library (check-lib)' \
	  '  make check-lib     dsp/tonewheel.lib: every public function documented, its Usage, Example and Test compiled and run' \
	  '  make lib-doc       Rewrite docs/tonewheel.md and tests/tonewheel_tests.dsp from the documentation of the library' \
	  '  make diagrams      Draw docs/images/tonewheel-*.svg' \
	  '  make check-robust  faustcheck: extremes, jumps, reinit, sr, precision, pitch, clicks, long (faustcheck.json)' \
	  '  make parity        The programs, the page and the plugin against the JSFX, sample by sample (needs numpy)' \
	  '  make web           Compile the programs of the page to web/wasm (committed)' \
	  '  make web-serve     Serve the page on http://127.0.0.1:$(PORT)/web/' \
	  '  make web-test      Play the demo of the page without a browser' \
	  '  make cpp           Write the C++ of the programs to generated/' \
	  '  make iplug2        Download iPlug2 and the VST3 and CLAP SDKs to build/iPlug2, at pinned versions' \
	  '  make plugin        Build the plugin: build/plugin/out/FaustTonewheel.{app,vst3,clap,component}' \
	  '  make plugin-test   Load the CLAP and play it as a host does (macOS)' \
	  '  make tables        Rewrite dsp/tonewheeltables.lib, web/programs.js and plugin/programs.h from the JSFX' '' \
	  'DSPPORTS=DIR for parity and tables: a checkout of DSP-Ports-JSFX (default: downloaded to build/tonewheel-jsfx).' \
	  'Needs faust-rs 0.10, the Faust libraries 2.89, faustprobe, Node 18; for make web wasm-opt (binaryen); for make cpp the headers of' \
	  'faust; for the plugin CMake and a C++20 compiler; for check-robust: python3 -m pip install faustcheck'

check:
	$(PYTHON) scripts/version.py
	ls dsp/*.dsp | xargs -P 4 -I{} $(FAUSTRS) --timeout 0 -double -I dsp {} -o /dev/null
	$(MAKE) check-lib

check-lib:
	FAUSTRS="$(FAUSTRS)" FAUSTPROBE="$(FAUSTPROBE)" FAUST="$(FAUST)" $(PYTHON) scripts/check_lib.py

lib-doc:
	FAUSTRS="$(FAUSTRS)" FAUSTPROBE="$(FAUSTPROBE)" FAUST="$(FAUST)" $(PYTHON) scripts/check_lib.py --write

diagrams:
	$(PYTHON) scripts/gen_diagrams.py

check-robust:
	scripts/check.sh 3

tables: | $(DSPPORTS)
	$(PYTHON) scripts/gen_tables.py "$(JSFX)" > build/tonewheeltables.lib
	mv build/tonewheeltables.lib dsp/tonewheeltables.lib
	$(PYTHON) scripts/gen_programs.py "$(JSFX)"

# ---- C++
cpp: generated/organ_dsp.h

generated/organ_dsp.h: dsp/organ.dsp $(PAGES:%=dsp/%.dsp) $(LIBS) plugin/faust-class.cpp
	@mkdir -p generated
	$(CPP) -cn organ_dsp $< -o $@

# ---- Web. The organ in two programs: V8 compiles its loop badly when it is a single one (21 % of a core, and not 12).
web: $(PAGES:%=web/wasm/%.wasm)

web/wasm/%.wasm: dsp/%.dsp $(LIBS)
	@mkdir -p build web/wasm
	$(FAUSTRS) -lang wasm -double --timeout 0 --table-init const -I dsp $< -o build/$*.wasm
	$(WASMOPT) build/$*.wasm -o $@
	cp build/$*.json web/wasm/$*.json

web-serve:
	$(PYTHON) scripts/web_serve.py $(PORT)

web-test:
	$(NODE) tests/web_demo.mjs

# ---- Plugin
iplug2:
	scripts/fetch_iplug2.sh

plugin: cpp
	$(CMAKE) -S plugin -B build/plugin -DCMAKE_BUILD_TYPE=Release -DFAUST_INCLUDE_DIR="$(FAUST_INC_DIR)"
	$(CMAKE) --build build/plugin --config Release --parallel $(JOBS)

plugin-test:
	$(CXX) -std=c++20 -O1 -I build/iPlug2/Dependencies/IPlug/CLAP_SDK/include tests/clap_host.cpp -o build/clap_host
	build/clap_host build/plugin/out/FaustTonewheel.clap/Contents/MacOS/FaustTonewheel "$(CURDIR)/build/plugin/out/FaustTonewheel.clap"

include tests/parity.mk
