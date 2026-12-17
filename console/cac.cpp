#include "../src/modules/individual/variant_mine.hpp"
#include <iostream>

using namespace TaskVariant;

// Чтение одной строки, содержащей число.
bool readValue(const char* prompt, std::string& text) {
    std::cout << prompt;
    if (!std::getline(std::cin, text)) return false;
    return text.find_first_not_of("0123456789.") == std::string::npos
        && !text.empty();
}

bool readInput(Input& in) {
    std::string m, s, n;
    if (!readValue("Marketing (RUB): ", m) ||
        !readValue("Sales (RUB): ", s) ||
        !readValue("New customers: ", n)) return false;
    in = parse("{\"marketing_spend\":" + m +
               ",\"sales_cost\":" + s + ",\"new_customers\":" + n + "}");
    return true;
}

void printResult(const Output& out) {
    std::cout << "Total: " << detail::rubles(out.total) << " RUB\n"
              << "CAC: " << detail::rubles(out.cac) << " RUB\n";
}

int main() {
    Input in;
    if (!readInput(in)) {
        std::cerr << "Invalid number\n";
        return 1;
    }
    std::string error = validate(in);
    if (!error.empty()) {
        std::cerr << error << '\n';
        return 1;
    }
    printResult(calculate(in));
    return 0;
}
