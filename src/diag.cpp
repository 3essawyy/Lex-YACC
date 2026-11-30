// diag.cpp - error and warning collection.
#include "diag.hpp"

#include <algorithm>
#include <vector>

namespace {
struct Entry {
    Diag kind;
    int line;
    std::string message;
};
std::vector<Entry> entries;

const char *label(Diag kind) {
    switch (kind) {
        case Diag::Lexical:  return "lexical error";
        case Diag::Syntax:   return "syntax error";
        case Diag::Semantic: return "semantic error";
        default:             return "warning";
    }
}
}  // namespace

void report(Diag kind, int line, const std::string &message) {
    for (const Entry &e : entries)
        if (e.kind == kind && e.line == line && e.message == message) return;
    entries.push_back({kind, line, message});
}

int errorCount(Diag kind) {
    return static_cast<int>(std::count_if(entries.begin(), entries.end(),
        [kind](const Entry &e) { return e.kind == kind; }));
}

int warningCount() { return errorCount(Diag::Warning); }

int totalErrors() { return static_cast<int>(entries.size()) - warningCount(); }

void printDiagnostics(FILE *out) {
    std::stable_sort(entries.begin(), entries.end(),
        [](const Entry &a, const Entry &b) { return a.line < b.line; });
    for (const Entry &e : entries)
        std::fprintf(out, "line %d: %s: %s\n", e.line, label(e.kind), e.message.c_str());
}
