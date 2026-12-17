#pragma once
#include <string>
#include <stdexcept>

namespace TaskVariant {
using Money = long long; // копейки
constexpr Money maxSpend = 100000000000000LL;
constexpr int maxClients = 1000000000;

struct Input {
    Money marketing = 0, sales = 0;
    int clients = 0;
    std::string error;
};
struct Output {
    Money total, cac;
};

// Узкий формат: объект с тремя числовыми полями.
namespace detail {
class Parser {
    const std::string& s;
    std::size_t pos = 0;

    void space() {
        pos = s.find_first_not_of(" \r\n\t", pos);
        if (pos == std::string::npos) pos = s.size();
    }
    bool take(char c) {
        if (pos == s.size() || s[pos] != c) return false;
        ++pos;
        return true;
    }
    void expect(char c) {
        space();
        if (!take(c)) throw std::invalid_argument("Invalid JSON");
    }
    bool digit() const {
        return pos < s.size() && s[pos] >= '0' && s[pos] <= '9';
    }
    Money number(bool amount) {
        space();
        if (!digit())
            throw std::invalid_argument("Expected nonnegative number");
        Money n = 0;
        if (!take('0')) {
            while (digit()) {
                n = n * 10 + (s[pos++] - '0');
                if (n > maxSpend / 100)
                    throw std::invalid_argument("Value too large");
            }
        }
        if (amount) {
            n *= 100;
            if (take('.')) {
                if (!digit()) throw std::invalid_argument("Missing cents");
                n += 10 * (s[pos++] - '0');
                if (digit()) n += s[pos++] - '0';
            }
        }
        if (digit() || take('.') || take('e') || take('E'))
            throw std::invalid_argument("Invalid numeric format");
        return n;
    }

public:
    explicit Parser(const std::string& body) : s(body) {}
    Input read() {
        Input in;
        int seen = 0;
        expect('{');
        space();
        if (!take('}')) {
            do {
                expect('"');
                auto end = s.find('"', pos);
                if (end == std::string::npos)
                    throw std::invalid_argument("Unclosed field name");
                auto key = s.substr(pos, end - pos);
                pos = end + 1;
                expect(':');
                int bit = key == "marketing_spend" ? 1 :
                          key == "sales_cost" ? 2 :
                          key == "new_customers" ? 4 : 0;
                if (!bit) throw std::invalid_argument("Unknown field");
                if (seen & bit)
                    throw std::invalid_argument("Duplicate field");
                seen |= bit;
                auto v = number(bit != 4);
                if (bit == 1) in.marketing = v;
                if (bit == 2) in.sales = v;
                if (bit == 4) {
                    if (v > maxClients)
                        throw std::invalid_argument("Too many customers");
                    in.clients = static_cast<int>(v);
                }
                space();
            } while (take(','));
            expect('}');
        }
        space();
        if (pos != s.size()) throw std::invalid_argument("Trailing data");
        if (seen != 7) in.error = "Missing required field";
        return in;
    }
};

inline std::string rubles(Money n) {
    return std::to_string(n / 100) + "." +
           std::to_string(100 + n % 100).substr(1);
}

inline Money totalCost(const Input& in) {
    return in.marketing + in.sales;
}
inline Money roundUnit(Money sum, int count) {
    // Округляем по остатку без арифметики с плавающей точкой.
    Money q = sum / count;
    Money r = sum % count;
    if (2 * r >= count) ++q;
    return q;
}
inline Output evaluate(const Input& in) {
    Money sum = totalCost(in);
    return {sum, roundUnit(sum, in.clients)};
}
} // namespace detail

inline Input parse(const std::string& body) {
    try { return detail::Parser(body).read(); }
    catch (const std::invalid_argument& e) {
        Input in;
        in.error = e.what();
        return in;
    }
}
inline std::string validate(const Input& in) {
    if (!in.error.empty()) return in.error;
    if (in.clients < 1 || in.clients > maxClients)
        return "new_customers must be in 1..1000000000";
    if (in.marketing < 0 || in.sales < 0 ||
        in.marketing > maxSpend || in.sales > maxSpend)
        return "Expenses must be in 0..1000000000000";
    return {};
}
inline Output calculate(const Input& in) {
    auto error = validate(in);
    if (!error.empty()) throw std::invalid_argument(error);
    return detail::evaluate(in);
}
inline std::string to_json(const Output& out) {
    return "{\"total_cost\":" + detail::rubles(out.total) +
           ",\"cac\":" + detail::rubles(out.cac) + "}";
}
} // namespace TaskVariant
