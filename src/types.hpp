// types.hpp - Nova's type names (a type is its name; anything that is not a
// built-in is a class) and compile-time constant helpers.
#ifndef NOVA_TYPES_HPP
#define NOVA_TYPES_HPP

#include <string>

inline const std::string ERROR_TYPE = "<error>";  // already reported; stay quiet

inline bool isNumeric(const std::string &t) { return t == "int" || t == "float" || t == "char"; }
inline bool isIntegral(const std::string &t) { return t == "int" || t == "char"; }
inline bool isBuiltin(const std::string &t) {
    return isNumeric(t) || t == "bool" || t == "string" || t == "void";
}
// widening order of the numeric types: char -> int -> float
inline int rank(const std::string &t) { return t == "float" ? 3 : t == "int" ? 2 : 1; }
// type an arithmetic operator works in (char is promoted to int)
inline std::string promote(const std::string &a, const std::string &b) {
    return (a == "float" || b == "float") ? "float" : "int";
}

// value of a char literal such as 'a' or '\n'
inline int charValue(const std::string &raw) {
    if (raw.size() < 3) return 0;
    if (raw[1] != '\\') return static_cast<unsigned char>(raw[1]);
    switch (raw[2]) {
        case 'n': return '\n';
        case 't': return '\t';
        case 'r': return '\r';
        case '0': return '\0';
        default:  return static_cast<unsigned char>(raw[2]);
    }
}

#endif
