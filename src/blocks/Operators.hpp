#pragma once

#include <algorithm>
#include <cmath>
#include <random>
#include <string>
#include "util/Cast.hpp"
#include "util/MathUtil.hpp"

inline std::mt19937 rng{std::random_device{}()};
inline std::uniform_real_distribution<double> dist(0.0, 1.0);

namespace Operators {
    inline double add(const std::any& num1, const std::any& num2) {
        return Cast::toNumber(num1) + Cast::toNumber(num2);
    }

    inline double subtract(const std::any& num1, const std::any& num2) {
        return Cast::toNumber(num1) - Cast::toNumber(num2);
    }

    inline double multiply(const std::any& num1, const std::any& num2) {
        return Cast::toNumber(num1) * Cast::toNumber(num2);
    }

    inline double divide(const std::any& num1, const std::any& num2) {
        return Cast::toNumber(num1) / Cast::toNumber(num2);
    }

    inline bool lt(const std::any& operand1, const std::any& operand2) {
        return Cast::compare(operand1, operand2) < 0;
    }

    inline bool equals(const std::any& operand1, const std::any& operand2) {
        return Cast::compare(operand1, operand2) == 0;
    }

    inline bool gt(const std::any& operand1, const std::any& operand2) {
        return Cast::compare(operand1, operand2) > 0;
    }

    inline bool and_(const std::any& operand1, const std::any& operand2) {
        return Cast::toBoolean(operand1) && Cast::toBoolean(operand2);
    }

    inline bool or_(const std::any& operand1, const std::any& operand2) {
        return Cast::toBoolean(operand1) || Cast::toBoolean(operand2);
    }

    inline bool not_(const std::any& operand) {
        return !Cast::toBoolean(operand);
    }

    inline double random(const std::any& from, const std::any& to) {
        const double nFrom = Cast::toNumber(from);
        const double nTo = Cast::toNumber(to);

        const double low = std::min(nFrom, nTo);
        const double high = std::max(nFrom, nTo);

        if (low == high)
            return low;

        const double r = dist(rng);

        if (Cast::isInt(from) && Cast::isInt(to)) {
            return low + std::floor(r * ((high + 1) - low));
        }

        return (r * (high - low)) + low;
    }

    inline std::string join(const std::any& string1, const std::any& string2) {
        std::string result = Cast::toString(string1);
        result += Cast::toString(string2);
        return result;
    }

    inline std::string letterOf(const std::any& letter, const std::any& string) {
        const double index = Cast::toNumber(letter) - 1.0;
        const std::string str = Cast::toString(string);
        if (index < 0.0 || index >= static_cast<double>(str.size())) return "";
        return std::string(1, str[static_cast<size_t>(index)]);
    }

    inline double length(const std::any& string) {
        return static_cast<double>(Cast::toString(string).size());
    }

    inline bool contains(const std::any& string1, const std::any& string2) {
        const std::string& string1Lower = JS::toLowerCase(Cast::toString(string1));
        const std::string& string2Lower = JS::toLowerCase(Cast::toString(string2));
        return string1Lower.find(string2Lower) != std::string::npos;
    }

    inline double mod(const std::any& num1, const std::any& num2) {
        const double n = Cast::toNumber(num1);
        const double modules = Cast::toNumber(num2);
        double result = std::fmod(n, modules);
        if (result / modules < 0) result += modules;  // Scratch mod uses floored division instead of truncated division, so we need to adjust the result if it's negative
        return result;
    }

    inline double round(const std::any& num) {
        return std::round(Cast::toNumber(num));
    }

    inline double mathOp(const std::string& operator_, const std::any& num) {
        const std::string op = JS::toLowerCase(operator_);
        const double n = Cast::toNumber(num);
        if (op == "abs") {
            return std::fabs(n);
        } else if (op == "floor") {
            return std::floor(n);
        } else if (op == "ceiling") {
            return std::ceil(n);
        } else if (op == "sqrt") {
            return std::sqrt(n);
        } else if (op == "sin") {
            return JS::toFixed(std::sin(n * M_PI / 180.0), 10);  // Convert degrees to radians
        } else if (op == "cos") {
            return JS::toFixed(std::cos(n * M_PI / 180.0), 10);  // Convert degrees to radians
        } else if (op == "tan") {
            return MathUtil::tan(n);  // Convert degrees to radians
        } else if (op == "asin") {
            return std::asin(n) * 180.0 / M_PI;  // Convert radians to degrees
        } else if (op == "acos") {
            return std::acos(n) * 180.0 / M_PI;  // Convert radians to degrees
        } else if (op == "atan") {
            return std::atan(n) * 180.0 / M_PI;  // Convert radians to degrees
        } else if (op == "ln") {
            return std::log(n);
        } else if (op == "log") {
            return std::log10(n);
        } else if (op == "e ^") {
            return std::exp(n);
        } else if (op == "10 ^") {
            return std::pow(10.0, n);
        }
        return 0;  // Default case, should not happen
    }
}