#include "../src/modules/individual/variant_mine.hpp"
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace TaskVariant;

bool readValue(const char* prompt, std::string& text) {
    std::cout << prompt;
    if (!std::getline(std::cin, text)) return false;
    return text.find_first_not_of("0123456789.") == std::string::npos
        && !text.empty();
}
bool readCosts(Input& in, std::string m = {}) {
    std::string s, n;
    if ((m.empty() && !readValue("Marketing (RUB): ", m)) ||
        m.find_first_not_of("0123456789.") != std::string::npos ||
        !readValue("Sales (RUB): ", s) ||
        !readValue("New customers: ", n)) return false;
    in = parse("{\"marketing_spend\":" + m +
               ",\"sales_cost\":" + s + ",\"new_customers\":" + n + "}");
    return true;
}
bool readInput(Input& in) {
    std::string first;
    std::cout << "Marketing (RUB) or channels: ";
    if (!std::getline(std::cin, first) || first.empty()) return false;
    if (first != "channels") return readCosts(in, first);

    std::string count, plan;
    if (!readValue("Channel count (1-32): ", count) || count.size() > 2 ||
        count.find('.') != std::string::npos) return false;
    int size = std::stoi(count);
    if (size < 1 || size > static_cast<int>(maxChannels)) return false;
    std::cout << "Planned CAC (blank to skip): ";
    if (!std::getline(std::cin, plan)) return false;
    if (plan.find_first_not_of("0123456789.") != std::string::npos) return false;
    std::string body = "{\"channels\":[";
    for (int i = 0; i < size; ++i) {
        std::string name, m, s, n;
        std::cout << "Channel " << i + 1 << " name: ";
        if (!std::getline(std::cin, name) ||
            name.find_first_of("\"\\") != std::string::npos ||
            !readValue("Marketing (RUB): ", m) ||
            !readValue("Sales (RUB): ", s) ||
            !readValue("New customers: ", n)) return false;
        if (i) body += ',';
        body += "{\"name\":\"" + name + "\",\"marketing_spend\":" + m +
                ",\"sales_cost\":" + s + ",\"new_customers\":" + n + "}";
    }
    body += ']';
    if (!plan.empty()) body += ",\"planned_cac\":" + plan;
    in = parse(body + "}");
    return true;
}
void printResult(const Output& out) {
    using detail::rubles;
    for (const auto& row : out.rows) {
        std::cout << row.name << " | cost " << rubles(row.total)
                  << " | clients " << row.clients << " | CAC " << rubles(row.cac);
        if (out.plan) std::cout << " | deviation " << rubles(row.cac - *out.plan);
        std::cout << '\n';
    }
    if (!out.rows.empty()) {
        std::cout << "Lowest CAC: " << detail::names(out.best)
                  << "\nHighest CAC: " << detail::names(out.worst)
                  << "\nCustomers: " << out.clients << '\n';
    }
    std::cout << "Total: " << rubles(out.total) << " RUB\n"
              << "CAC: " << rubles(out.cac) << " RUB\n";
    if (out.plan) std::cout << "Deviation: " << rubles(out.cac - *out.plan) << " RUB\n";
}
int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    Input in;
    if (!readInput(in)) {
        std::cerr << "Invalid input\n";
        return 1;
    }
    auto error = validate(in);
    if (!error.empty()) {
        std::cerr << error << '\n';
        return 1;
    }
    printResult(calculate(in));
    return 0;
}
