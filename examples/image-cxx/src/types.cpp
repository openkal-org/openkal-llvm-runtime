// Two units have a type of one name each (types_other.cpp), in an unnamed namespace and in a function
// declared static. In an image two types of one name are one type (a library's class, in the program
// and in the library), and these are not.
#include <any>
#include <string_view>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>

#include "check.h"

void throw_the_others_type();
std::type_index the_others_type();
std::type_index the_others_local_type();
std::any the_others_value();

namespace { struct Own { int here = 1; }; }

static std::type_index local_type() { struct Local {}; return typeid(Local); }

void types_of_one_unit() {
    const std::type_index mine = typeid(Own), other = the_others_type();
    check(std::string_view(mine.name()) == other.name() && mine != other, "two types of one unit each are two, with one name");
    check((mine < other) != (other < mine), "and one of them is before the other");
    const std::type_index local = local_type(), other_local = the_others_local_type();
    check(std::string_view(local.name()) == other_local.name() && local != other_local, "as are two of a function declared static");
    const std::unordered_map<std::type_index, int> by_type{ { mine, 1 }, { other, 2 } };
    check(by_type.size() == 2 && by_type.at(mine) == 1 && by_type.at(other) == 2, "a map has an entry for each");

    bool as_mine = false, as_any = false;
    try { throw_the_others_type(); }
    catch (const Own&) { as_mine = true; }
    catch (...) { as_any = true; }
    check(as_any && !as_mine, "an exception of the other's type is not caught as this one's");
    const std::any value = the_others_value();
    check(std::any_cast<Own>(&value) == nullptr, "nor is a value of it taken for one of this");
}
