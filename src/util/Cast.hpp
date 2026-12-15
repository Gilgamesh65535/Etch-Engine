#pragma once

#include <any>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <list>
#include <random>
#include <string>
#include <variant>
#include "js/JSLib.hpp"

class Cast {
public:
    inline static double toNumber(const std::any& value) {
        if (value.type() == typeid(double)) {
            const double number = std::any_cast<double>(value);
            if (std::isnan(number)) return 0.0;  // Return 0.0 for NaN values
            else return number;  // Already a number, return it directly
        }
        const double n = JS::Number(value);
        if (std::isnan(n)) return 0.0;  // Return 0.0 for NaN values
        return n;
    }

    inline static bool toBoolean(const std::any& value) {
        if (value.type() == typeid(bool)) {
            return std::any_cast<bool>(value);
        } else if (value.type() == typeid(std::string)) {
            if (std::any_cast<std::string>(value).empty() ||
                std::any_cast<std::string>(value) == "0" ||
                JS::toLowerCase(std::any_cast<std::string>(value)) == "false") {
                return false;  // Empty string, "0", or "false" is false
            }
            return true;
        }

        return JS::Boolean(value);  // Fallback to JS::Boolean for other types
    }

    inline static std::string toString(const std::any& value) {
        return JS::String(value);
    }

    inline static std::list<double> toRgbColorList(const std::any& value) {
        return {0.0, 0.0, 0.0};  // Stub
    }

    inline static bool isWhiteSpace(const std::string& s) {
        return s.find_first_not_of(" \t\n\r\f\v") == std::string::npos;
    }

    inline static double compare(const std::any& v1, const std::any& v2) {
        double n1 = JS::Number(v1);
        double n2 = JS::Number(v2);
        if (n1 == 0.0 && v1.type() == typeid(std::string) && Cast::isWhiteSpace(std::any_cast<std::string>(v1))) {
            n1 = std::numeric_limits<double>::quiet_NaN();  // Treat whitespace as NaN for comparison
        } else if (n2 == 0.0 && v2.type() == typeid(std::string) && Cast::isWhiteSpace(std::any_cast<std::string>(v2))) {  // Yes this is also else if in the Scratch VM for some reason
            n2 = std::numeric_limits<double>::quiet_NaN();  // Treat whitespace as NaN for comparison
        }
        if (std::isnan(n1) || std::isnan(n2)) {
            const std::string s1 = JS::toLowerCase(Cast::toString(v1));
            const std::string s2 = JS::toLowerCase(Cast::toString(v2));
            if (s1 < s2) return -1.0;
            else if (s1 > s2) return 1.0;
            else return 0.0;
        }
        if ((std::isinf(n1) && n1 > 0.0) && (std::isinf(n2) && n2 > 0.0) ||
            (std::isinf(n1) && n1 < 0.0) && (std::isinf(n2) && n2 < 0.0)) {
            return 0.0;  // Both are positive or negative infinity, treat as equal
        }
        return n1 - n2;
    }

    inline static bool isInt(const std::any& val) {
        if (val.type() == typeid(double)) {
            if (std::isnan(std::any_cast<double>(val))) return true;  // NaN is an integer according to Scratch I guess
            return std::any_cast<double>(val) == JS::parseInt(val, 10);
        } else if (val.type() == typeid(bool)) {
            return true;  // Booleans are integers in Scratch
        } else if (val.type() == typeid(std::string)) {
            return JS::indexOf(std::any_cast<std::string>(val), ".") < 0;  // No decimal point, so it's an integer
        }
        return false;
    }

    using ListIndex = std::variant<double, std::string>;

    inline static ListIndex LIST_ALL() { return std::string("ALL"); }
    inline static ListIndex LIST_INVALID() { return std::string("INVALID"); }

    inline static ListIndex toListIndex(const std::any& index, size_t length, bool acceptAll = false) {
        if (index.type() != typeid(double)) {
            if (index.type() == typeid(std::string)) {
                const std::string s = JS::toLowerCase(Cast::toString(index));
                if (s == "all") {
                    return acceptAll ? LIST_ALL() : LIST_INVALID();
                }
                if (s == "last") {
                    return length > 0 ? ListIndex(static_cast<double>(length)) : LIST_INVALID();
                }
                if (s == "random" || s == "any") {
                    static thread_local std::mt19937 randomEngine{std::random_device{}()};
                    return length > 0
                        ? ListIndex(static_cast<double>(std::uniform_int_distribution<size_t>(1, length)(randomEngine)))
                        : LIST_INVALID();
                }
            }
        }

        const double idx = std::floor(Cast::toNumber(index));
        if (idx < 1.0 || idx > static_cast<double>(length)) {
            return LIST_INVALID();
        }
        return ListIndex(idx);
    }
};