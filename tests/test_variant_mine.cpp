#include "../src/modules/individual/variant_mine.hpp"
#include <iostream>

int main() {
    using namespace TaskVariant;
    struct Case { const char* body; Money total, cac; };
    // -1 означает ожидаемую ошибку.
    const Case cases[] = {
        {R"({"marketing_spend":45000,"sales_cost":15000,"new_customers":120})", 6000000, 50000},
        {R"({"marketing_spend":0,"sales_cost":0,"new_customers":1})", 0, 0},
        {R"({"marketing_spend":100,"sales_cost":0,"new_customers":3})", 10000, 3333},
        {R"({"marketing_spend":0.01,"sales_cost":0,"new_customers":2})", 1, 1},
        {R"({"marketing_spend":0,"sales_cost":1,"new_customers":1000000000})", 100, 0},
        {R"({"marketing_spend":1000000000000,"sales_cost":1000000000000,"new_customers":1})", 200000000000000, 200000000000000},
        {R"({"marketing_spend":2.15,"sales_cost":0.85,"new_customers":4})", 300, 75},
        {R"({"marketing_spend":0,"sales_cost":0.01,"new_customers":1})", 1, 1},
        {R"({"marketing_spend":0.01,"sales_cost":0,"new_customers":3})", 1, 0},
        {R"({"marketing_spend":0.02,"sales_cost":0,"new_customers":3})", 2, 1},
        {R"({"marketing_spend":1.50,"sales_cost":0.50,"new_customers":2})", 200, 100},
        {R"({"marketing_spend":20,"sales_cost":80,"new_customers":8})", 10000, 1250},
        {R"({"marketing_spend":10.1,"sales_cost":0.1,"new_customers":3})", 1020, 340},
        {R"({"marketing_spend":0,"sales_cost":1000000000000,"new_customers":1000000000})", 100000000000000, 100000},
        {R"({"marketing_spend":1000000000000,"sales_cost":0,"new_customers":1000000000})", 100000000000000, 100000},
        {R"({"marketing_spend":0.99,"sales_cost":0.01,"new_customers":1})", 100, 100},
        {R"({"marketing_spend":1,"sales_cost":0,"new_customers":8})", 100, 13},
        {R"({"marketing_spend":200,"sales_cost":300,"new_customers":5})", 50000, 10000},
        {R"({"marketing_spend":45000,"sales_cost":15000,"new_customers":150})", 6000000, 40000},
        {R"({"marketing_spend":45000,"sales_cost":15000,"new_customers":100})", 6000000, 60000},
        {R"({"marketing_spend":45000,"sales_cost":0,"new_customers":120})", 4500000, 37500},
        {R"({"marketing_spend":30000,"sales_cost":15000,"new_customers":120})", 4500000, 37500},
        {R"({"marketing_spend":30000,"sales_cost":15000,"new_customers":150})", 4500000, 30000},
        {R"({"marketing_spend":1,"sales_cost":0,"new_customers":6})", 100, 17},
        {R"({"marketing_spend":1,"sales_cost":1,"new_customers":0})", -1, -1},
        {R"({"marketing_spend":1,"sales_cost":1,"new_customers":-1})", -1, -1},
        {R"({"marketing_spend":1,"sales_cost":1,"new_customers":1.5})", -1, -1},
        {R"({"marketing_spend":1,"sales_cost":1,"new_customers":true})", -1, -1},
        {R"({"marketing_spend":1,"sales_cost":1,"new_customers":1000000001})", -1, -1},
        {R"({"marketing_spend":1,"sales_cost":1,"new_customers":"2"})", -1, -1},
        {R"({"marketing_spend":1,"sales_cost":1,"new_customers":01})", -1, -1},
        {R"({"marketing_spend":1,"sales_cost":1,"new_customers":1e2})", -1, -1},
        {R"({"marketing_spend":-1,"sales_cost":0,"new_customers":1})", -1, -1},
        {R"({"marketing_spend":0.001,"sales_cost":0,"new_customers":1})", -1, -1},
        {R"({"marketing_spend":"1","sales_cost":0,"new_customers":1})", -1, -1},
        {R"({"marketing_spend":null,"sales_cost":0,"new_customers":1})", -1, -1},
        {R"({"marketing_spend":1000000000000.01,"sales_cost":0,"new_customers":1})", -1, -1},
        {R"({"marketing_spend":1.,"sales_cost":0,"new_customers":1})", -1, -1},
        {R"({"marketing_spend":1e2,"sales_cost":0,"new_customers":1})", -1, -1},
        {R"({"marketing_spend":+1,"sales_cost":0,"new_customers":1})", -1, -1},
        {R"({"marketing_spend":0,"sales_cost":-1,"new_customers":1})", -1, -1},
        {R"({})", -1, -1},
        {R"([])", -1, -1},
        {R"({)", -1, -1},
        {R"({"sales_cost":0,"sales_cost":1})", -1, -1},
        {R"({"marketing_spend":1,"sales_cost":2,"new_customers":3,"extra":2})", -1, -1},
        {R"({"marketing_spend":1,"sales_cost":2,"new_customers":3}!)", -1, -1},
        {R"({"marketing_spend":1,"sales_cost":1000000000000000000000000000000,"new_customers":1})", -1, -1},
    };
    int passed = 0, index = 0;
    for (const auto& item : cases) {
        Input in = parse(item.body);
        bool valid = validate(in).empty();
        bool ok = !valid && item.total == -1;
        if (valid) {
            Output out = calculate(in);
            ok = out.total == item.total && out.cac == item.cac;
        }
        if (ok) ++passed;
        std::cout << ++index << (ok ? " PASS " : " FAIL ")
                  << item.body << '\n';
    }
    std::cout << passed << "/" << index << '\n';
    return passed == index ? 0 : 1;
}
