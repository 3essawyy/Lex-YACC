// ast.cpp - node arena.
#include "ast.hpp"

#include <memory>

Node *astRoot = nullptr;

Node *makeNode(Kind kind, int line) {
    static std::vector<std::unique_ptr<Node>> arena;
    arena.push_back(std::make_unique<Node>(kind, line));
    return arena.back().get();
}
