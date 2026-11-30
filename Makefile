# Nova compiler build (run inside WSL / Linux). Relative paths only: the
# project path contains spaces, which make cannot handle in targets.
#
#   make            build ./nova
#   make run F=tests/ta/test1.txt
#   make test       run every file in tests/
#   make dist       build dist/Nova-Phase1.zip (the hand-in)
#   make clean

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

# The generated scanner is C; compiling it with g++ is what lets Phase 2 use
# std::string / std::vector in the grammar actions (ADR-002).
$(TARGET): $(GEN_PARSER) $(GEN_LEXER) $(wildcard src/*.cpp) $(wildcard src/*.hpp)
	$(CXX) $(CXXFLAGS) -I$(BUILD) -Isrc -o $@ \
		$(BUILD)/parser.tab.cpp $(GEN_LEXER) $(wildcard src/*.cpp)

run: $(TARGET)
	./$(TARGET) $(F)

test: $(TARGET)
	python3 tests/run_tests.py

# Submission zip: sources, Makefile, README, language spec, tests, plus the
# generated parser/lexer so it also builds with only g++ (no flex/bison).
DIST_NAME := Nova-Phase1
DIST_DIR  := $(BUILD)/$(DIST_NAME)

dist: $(TARGET)
	rm -rf $(DIST_DIR) dist
	mkdir -p $(DIST_DIR)/generated dist
	cp -r src tests Makefile README.md $(DIST_DIR)/
	cp docs/architecture/HLD.md $(DIST_DIR)/LANGUAGE.md
	cp docs/architecture/architecture.png $(DIST_DIR)/
	sed -i 's#(docs/architecture/HLD.md)#(LANGUAGE.md)#' $(DIST_DIR)/README.md
	cp $(GEN_PARSER) $(GEN_LEXER) $(DIST_DIR)/generated/
	cd $(BUILD) && python3 -m zipfile -c ../dist/$(DIST_NAME).zip $(DIST_NAME)
	@echo "created dist/$(DIST_NAME).zip"

clean:
	rm -rf $(BUILD) $(TARGET) dist
