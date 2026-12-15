#pragma once

#include <algorithm>
#include <any>
#include <cmath>
#include <sstream>
#include <string>
#include "Variable.hpp"

namespace JS {
    inline double Number(const std::any& value) {
        if (value.type() == typeid(double)) {  // Already a number, doesn't get much simpler than this
            double n = std::any_cast<double>(value);
            return std::isnan(n) ? std::numeric_limits<double>::quiet_NaN() : n;
        } else if (value.type() == typeid(bool)) {  // Boolean to number conversion, also incredibly simple
            return std::any_cast<bool>(value) ? 1.0 : 0.0;
        } else if (value.type() == typeid(std::string)) {  // String to number conversion, yes Scratch uses this, try adding "0xFF" to "10e2"
            std::string s = std::any_cast<std::string>(value);

            // Trim whitespace
            s.erase(0, s.find_first_not_of(" \t\n\r\f\v"));
            s.erase(s.find_last_not_of(" \t\n\r\f\v") + 1);

            if (s.empty()) return 0.0;
            if (s == "Infinity" || s == "+Infinity") return std::numeric_limits<double>::infinity();
            if (s == "-Infinity") return -std::numeric_limits<double>::infinity();

            // If the first character isn't a digit, a sign, or a decimal point, it's NaN
            if (!std::isdigit(s[0]) && s[0] != '+' && s[0] != '-' && s[0] != '.') {
                return std::numeric_limits<double>::quiet_NaN();
            }

            // Hex, binary, octal
            if (s.size() > 2 && s[0] == '0') {
                try {
                    if (s[1] == 'x' || s[1] == 'X') return static_cast<double>(std::stoll(s, nullptr, 16));
                    if (s[1] == 'b' || s[1] == 'B') return static_cast<double>(std::stoll(s, nullptr, 2));
                    if (s[1] == 'o' || s[1] == 'O') return static_cast<double>(std::stoll(s, nullptr, 8));
                } catch (...) {
                    return std::numeric_limits<double>::quiet_NaN();
                }
            }

            // General number
            try {
                size_t idx;
                double result = std::stod(s, &idx);
                if (idx != s.size()) return std::numeric_limits<double>::quiet_NaN();  // trailing chars like "100a"
                return result;
            } catch (...) {
                return std::numeric_limits<double>::quiet_NaN();
            }
        }

        return std::numeric_limits<double>::quiet_NaN();  // null, undefined, etc.
    }

    inline bool Boolean(const std::any& value) {
        // Some of this stuff is redundant and already handled with Cast::toBoolean, but compiler optimizations exist so I don't care
        if (value.type() == typeid(bool)) {
            return std::any_cast<bool>(value);  // True is true, false is false, don't get confused now
        } else if (value.type() == typeid(double)) {
            double n = std::any_cast<double>(value);
            return n != 0.0 && !std::isnan(n);  // 0 and NaN are false, everything else is true
        } else if (value.type() == typeid(std::string)) {
            return !std::any_cast<std::string>(value).empty();  // Empty string is false, non-empty string is true
        } else if (value.type() == typeid(std::vector<std::any>)) {
            return true;  // All arrays are true in JS
        } else if (value.type() == typeid(std::nullptr_t)) {
            return false;  // null is false
        } else if (value.type() == typeid(std::monostate)) {
            return false;  // undefined is false
        }
        return false;  // null, undefined, etc.
    }

    inline std::string String(const std::any& value) {
        if (value.type() == typeid(std::string)) {
            return std::any_cast<std::string>(value);
        } else if (value.type() == typeid(const char*)) {
            return std::any_cast<const char*>(value);
        } else if (value.type() == typeid(double)) {
            double d = std::any_cast<double>(value);
            if (std::isnan(d)) return "NaN";
            if (std::isinf(d)) return d > 0 ? "Infinity" : "-Infinity";
            // If it's a whole number, return it without decimal point
            if (d == std::floor(d) && std::abs(d) < 1e15) {
                return std::to_string(static_cast<long long>(d));
            }
            // Otherwise let the normal float formatting handle it
            std::ostringstream oss;
            oss << d;
            return oss.str();
        } else if (value.type() == typeid(bool)) {
            return std::any_cast<bool>(value) ? "true" : "false";
        } else if (value.type() == typeid(std::nullptr_t)) {
            return "null";
        } else if (value.type() == typeid(std::monostate)) {
            return "undefined";
        }
        return "";  // Default case, should not happen
    }

    inline std::string toLowerCase(std::string str) {
        std::transform(str.begin(), str.end(), str.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return str;
    }

    inline double parseInt(const std::any& value, int radix = 10) {
        const double NaN = std::numeric_limits<double>::quiet_NaN();

        if (value.type() == typeid(bool)) {
            return std::any_cast<bool>(value) ? 1.0 : 0.0;
        }

        if (value.type() == typeid(double)) {
            return std::trunc(std::any_cast<double>(value));
        }

        if (value.type() != typeid(std::string))
            return NaN;

        const std::string& str = std::any_cast<const std::string&>(value);

        if (radix < 2 || radix > 36)
            return NaN;

        try {
            size_t idx;
            long long result = std::stoll(str, &idx, radix);

            if (idx == 0)
                return NaN;

            return static_cast<double>(result);
        } catch (...) {
            return NaN;
        }
    }

    inline int indexOf(const std::any& value, const std::string& search) {
        if (value.type() != typeid(std::string)) return -1;
        const std::string& str = std::any_cast<const std::string&>(value);
        size_t pos = str.find(search);
        return (pos != std::string::npos) ? static_cast<int>(pos) : -1;
    }

    inline double toFixed(double value, int digits = 0) {
        if (std::isnan(value)) return std::numeric_limits<double>::quiet_NaN();
        if (std::isinf(value)) return value;

        std::ostringstream out;
        out.precision(digits);
        out << std::fixed << value;
        return std::stod(out.str());
    }
}