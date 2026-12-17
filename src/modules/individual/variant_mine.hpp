#pragma once
#include <string>
#include <stdexcept>
#include <vector>
#include <optional>
#include <set>

namespace TaskVariant {
using Money = long long; // копейки
constexpr Money maxSpend = 100000000000000LL;
constexpr int maxClients = 1000000000;
constexpr std::size_t maxChannels = 32;

struct Costs {
    Money marketing = 0, sales = 0;
    int clients = 0;
};
struct Channel : Costs {
    std::string name;
};
struct Input : Costs {
    std::string error;
    std::vector<Channel> channels;
    std::optional<Money> plan;
};
struct Row {
    std::string name;
    Money total, clients, cac;
};
struct Output {
    Money total = 0, cac = 0, clients = 0;
    std::optional<Money> plan;
    std::vector<Row> rows;
    std::vector<std::string> best, worst;
};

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

    // Имена каналов допускают латиницу, русские буквы и цифры.
    unsigned codepoint() {
        if (pos == s.size()) throw std::invalid_argument("Truncated string");
        unsigned c = static_cast<unsigned char>(s[pos++]);
        if (c == '\\' && take('u')) {
            c = 0;
            for (int i = 0; i < 4; ++i) {
                if (pos == s.size()) throw std::invalid_argument("Bad escape");
                char h = s[pos++];
                c *= 16;
                if (h >= '0' && h <= '9') c += h - '0';
                else if (h >= 'a' && h <= 'f') c += h - 'a' + 10;
                else if (h >= 'A' && h <= 'F') c += h - 'A' + 10;
                else throw std::invalid_argument("Bad escape");
            }
        } else if (c >= 128) {
            if ((c != 0xd0 && c != 0xd1) || pos == s.size())
                throw std::invalid_argument("Unsupported character");
            unsigned next = static_cast<unsigned char>(s[pos++]);
            if ((next & 0xc0) != 0x80)
                throw std::invalid_argument("Invalid UTF-8");
            c = ((c & 31) << 6) | (next & 63);
        }
        return c;
    }
    std::string word() {
        expect('"');
        std::string value;
        int length = 0;
        while (!take('"')) {
            if (++length > 60) throw std::invalid_argument("Name too long");
            unsigned c = codepoint();
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_' ||
                c == '.' || c == ' ') {
                value += static_cast<char>(c);
            } else if ((c >= 0x410 && c <= 0x44f) || c == 0x401 || c == 0x451) {
                value += static_cast<char>(0xc0 | (c >> 6));
                value += static_cast<char>(0x80 | (c & 63));
            } else throw std::invalid_argument("Unsupported character");
        }
        return value;
    }
    static void mark(int& mask, int bit) {
        if (mask & bit) throw std::invalid_argument("Duplicate field");
        mask |= bit;
    }
    void costField(const std::string& key, Costs& x, int& mask) {
        if (key == "marketing_spend") {
            mark(mask, 1);
            x.marketing = number(true);
        } else if (key == "sales_cost") {
            mark(mask, 2);
            x.sales = number(true);
        } else if (key == "new_customers") {
            mark(mask, 4);
            Money n = number(false);
            if (n > maxClients) throw std::invalid_argument("Too many customers");
            x.clients = static_cast<int>(n);
        } else throw std::invalid_argument("Unknown field");
    }
    Channel channel() {
        Channel ch;
        int mask = 0;
        expect('{');
        do {
            auto key = word();
            expect(':');
            if (key == "name") {
                mark(mask, 8);
                ch.name = word();
            } else costField(key, ch, mask);
            space();
        } while (take(','));
        expect('}');
        if (mask != 15) throw std::invalid_argument("Incomplete channel");
        return ch;
    }
    void readChannels(Input& in) {
        expect('[');
        space();
        if (take(']')) throw std::invalid_argument("Empty channels");
        do {
            if (in.channels.size() >= maxChannels)
                throw std::invalid_argument("Too many channels");
            in.channels.push_back(channel());
            space();
        } while (take(','));
        expect(']');
    }
public:
    explicit Parser(const std::string& body) : s(body) {}
    Input read() {
        Input in;
        int mask = 0;
        expect('{');
        space();
        if (!take('}')) {
            do {
                auto key = word();
                expect(':');
                if (key == "channels") {
                    mark(mask, 8);
                    readChannels(in);
                } else if (key == "planned_cac") {
                    mark(mask, 16);
                    in.plan = number(true);
                } else costField(key, in, mask);
                space();
            } while (take(','));
            expect('}');
        }
        space();
        if (pos != s.size()) throw std::invalid_argument("Trailing data");
        if ((mask & 15) != 7 && (mask & 15) != 8)
            in.error = (mask & 8) ? "Mixed input formats" : "Missing required field";
        return in;
    }
};

inline std::string rubles(Money n) {
    if (n < 0) return "-" + rubles(-n);
    return std::to_string(n / 100) + "." +
           std::to_string(100 + n % 100).substr(1);
}
inline Money totalCost(const Costs& x) {
    return x.marketing + x.sales;
}
inline Money roundUnit(Money sum, Money count) {
    Money q = sum / count;
    Money r = sum % count;
    if (2 * r >= count) ++q;
    return q;
}
inline std::string checkCosts(const Costs& in) {
    if (in.clients < 1 || in.clients > maxClients)
        return "new_customers must be in 1..1000000000";
    if (in.marketing < 0 || in.sales < 0 ||
        in.marketing > maxSpend || in.sales > maxSpend)
        return "Expenses must be in 0..1000000000000";
    return {};
}
// Сравнение по стоимости, отображаемой с точностью до копейки.
inline void rankChannels(Output& out) {
    Money low = out.rows.front().cac, high = low;
    for (const auto& row : out.rows) {
        if (row.cac < low) low = row.cac;
        if (row.cac > high) high = row.cac;
    }
    for (const auto& row : out.rows) {
        if (row.cac == low) out.best.push_back(row.name);
        if (row.cac == high) out.worst.push_back(row.name);
    }
}
inline Output evaluate(const Input& in) {
    Output out;
    out.plan = in.plan;
    if (in.channels.empty()) {
        out.total = totalCost(in);
        out.clients = in.clients;
    } else {
        for (const auto& ch : in.channels) {
            Money sum = totalCost(ch);
            out.total += sum;
            out.clients += ch.clients;
            out.rows.push_back({ch.name, sum, ch.clients, roundUnit(sum, ch.clients)});
        }
        rankChannels(out);
    }
    // Сначала складываем расходы, затем делим. Округляем только итог.
    out.cac = roundUnit(out.total, out.clients);
    return out;
}
inline std::string names(const std::vector<std::string>& items) {
    std::string result = "[";
    for (const auto& name : items) {
        if (result.size() > 1) result += ',';
        result += '"' + name + '"';
    }
    return result + "]";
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
    if (in.plan && (*in.plan < 0 || *in.plan > maxSpend))
        return "planned_cac outside allowed range";
    if (in.channels.empty()) return detail::checkCosts(in);
    if (in.marketing || in.sales || in.clients) return "Mixed input formats";
    if (in.channels.size() > maxChannels) return "Too many channels";
    std::set<std::string> used;
    for (const auto& ch : in.channels) {
        if (ch.name.empty() || ch.name.front() == ' ' || ch.name.back() == ' ')
            return "Empty or untrimmed channel name";
        if (!used.insert(ch.name).second) return "Duplicate channel name";
        auto err = detail::checkCosts(ch);
        if (!err.empty()) return ch.name + ": " + err;
    }
    return {};
}
inline Output calculate(const Input& in) {
    auto error = validate(in);
    if (!error.empty()) throw std::invalid_argument(error);
    return detail::evaluate(in);
}
inline std::string to_json(const Output& out) {
    using detail::rubles;
    std::string s = "{\"total_cost\":" + rubles(out.total) +
                    ",\"cac\":" + rubles(out.cac);
    if (out.plan) {
        s += ",\"planned_cac\":" + rubles(*out.plan);
        s += ",\"deviation\":" + rubles(out.cac - *out.plan);
    }
    if (!out.rows.empty()) {
        s += ",\"new_customers\":" + std::to_string(out.clients);
        s += ",\"best_channels\":" + detail::names(out.best);
        s += ",\"worst_channels\":" + detail::names(out.worst);
        s += ",\"channels\":[";
        bool first = true;
        for (const auto& row : out.rows) {
            if (!first) s += ',';
            first = false;
            s += "{\"name\":\"" + row.name + "\"";
            s += ",\"total_cost\":" + rubles(row.total);
            s += ",\"new_customers\":" + std::to_string(row.clients);
            s += ",\"cac\":" + rubles(row.cac);
            if (out.plan) s += ",\"deviation\":" + rubles(row.cac - *out.plan);
            s += '}';
        }
        s += ']';
    }
    return s + "}";
}
} // namespace TaskVariant
