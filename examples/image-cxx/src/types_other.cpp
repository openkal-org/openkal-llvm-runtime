// The other unit of types.cpp.
#include <any>
#include <typeindex>
#include <typeinfo>

namespace { struct Own { const char* there = "other"; }; }

static std::type_index local_type() { struct Local { int x; }; return typeid(Local); }

void throw_the_others_type() { throw Own{}; }
std::type_index the_others_type() { return typeid(Own); }
std::type_index the_others_local_type() { return local_type(); }
std::any the_others_value() { return Own{}; }
