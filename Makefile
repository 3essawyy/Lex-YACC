# Nova compiler build (run inside WSL / Linux). Relative paths only: the
# project path contains spaces, which make cannot handle in targets.
#
#   make            build ./nova
#   make run F=tests/run/04_classes.nv
#   make test       run every file in tests/
#   make dist       build dist/Nova-Phase2.zip (the hand-in)   [repo only]
#   make clean
#
# Without flex and bison (Linux or Windows), with the ready-made generated/ files:
#   g++ -std=c++17 -Igenerated -Isrc -o nova generated/parser.tab.cpp generated/lex.yy.cpp src/*.cpp
# On Windows add -static and use -o nova.exe. GUI: python gui/nova_gui.py

BISON    ?= bison
FLEX     ?= flex
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -g
BUILD    := build
TARGET   := nova

GEN_PARSER := $(BUILD)/parser.tab.cpp $(BUILD)/parser.tab.hpp
GEN_LEXER  := $(BUILD)/lex.yy.cpp

.PHONY: all run test dist clean

all: $(TARGET)

$(BUILD):
	mkdir -p $(BUILD)

# bison: -d writes the token header (parser.tab.hpp) the lexer includes.
# -Wall also reports conflicts; %expect 0 in parser.y turns them into errors.
$(GEN_PARSER) &: src/parser.y | $(BUILD)
	$(BISON) -d -Wall -o $(BUILD)/parser.tab.cpp src/parser.y

$(GEN_LEXER): src/lexer.l $(BUILD)/parser.tab.hpp | $(BUILD)
	$(FLEX) -o $(GEN_LEXER) src/lexer.l

# The generated scanner is C; compiling it with g++ is what lets the
# grammar actions use std::string / std::vector.
$(TARGET): $(GEN_PARSER) $(GEN_LEXER) $(wildcard src/*.cpp) $(wildcard src/*.hpp)
	$(CXX) $(CXXFLAGS) -I$(BUILD) -Isrc -o $@ \
		$(BUILD)/parser.tab.cpp $(GEN_LEXER) $(wildcard src/*.cpp)

run: $(TARGET)
	./$(TARGET) $(F)

test: $(TARGET)
	python3 tests/run_tests.py

# dist-start: repo only, not copied into the zip
# Submission zip: sources, GUI, tests and the report, plus the generated
# parser/lexer so it also builds with only g++ (no flex/bison).
# Only this phase's zip is replaced; other files in dist/ are left alone.
DIST_NAME := Nova-Phase2
DIST_DIR  := $(BUILD)/$(DIST_NAME)
REPORT    := docs/Report.docx

dist: $(TARGET)
	rm -rf $(DIST_DIR) dist/$(DIST_NAME).zip
	mkdir -p $(DIST_DIR)/generated $(DIST_DIR)/tools $(DIST_DIR)/gui dist
	cp -r src tests Makefile $(DIST_DIR)/
	cp gui/nova_gui.py $(DIST_DIR)/gui/
	cp tools/quadvm.py tools/difftest.py tools/fuzz.py $(DIST_DIR)/tools/
	rm -rf $(DIST_DIR)/tests/ta
	sed -i -e '/^# ta-start/,/^# ta-end/d' -e '/^tests\/ta /d' -e '/("ta", /d' $(DIST_DIR)/tests/run_tests.py
	cp $(REPORT) $(DIST_DIR)/Nova-Report.docx
	find $(DIST_DIR) -name __pycache__ -prune -exec rm -rf {} +
	sed -i -e '/^# dist-start/,/^# dist-end/d' -e '/repo only/d' -e 's/^\(.PHONY:.*\) dist/\1/' $(DIST_DIR)/Makefile
	@! grep -rnIE 'ADR-|REQ-[0-9]|HLD\.md|README|LANGUAGE|TA_ERRORS|tests/ta|docs/|source-of-truth' $(DIST_DIR) || { echo 'internal reference in the zip'; exit 1; }
	cp $(GEN_PARSER) $(GEN_LEXER) $(DIST_DIR)/generated/
	cd $(BUILD) && python3 -m zipfile -c ../dist/$(DIST_NAME).zip $(DIST_NAME)
	@echo "created dist/$(DIST_NAME).zip"
# dist-end

clean:
	rm -rf $(BUILD) $(TARGET) nova.exe
