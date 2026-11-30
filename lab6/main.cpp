#include "shop.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {
std::string readLine(const char* prompt) {
    std::cout << prompt << "> ";
    std::string line;
    if (!std::getline(std::cin, line)) throw std::runtime_error("End of input");
    return line;
}

template<class T = int>
T readNumber(const char* prompt) {
    std::istringstream input(readLine(prompt));
    T value;
    char extra;
    if (!(input >> value) || (input >> extra)) throw std::invalid_argument("Expected an integer");
    return value;
}

template<class Factory>
using Options = std::vector<std::pair<std::string, Factory>>;

template<class Factory>
Factory choose(const Options<Factory>& options) {
    for (std::size_t i = 0; i < options.size(); ++i) {
        std::cout << i + 1 << ". " << options[i].first << '\n';
    }
    int number = readNumber("Option");
    if (number < 1 || static_cast<std::size_t>(number) > options.size()) {
        throw std::invalid_argument("Unknown option");
    }
    return options[number - 1].second;
}

using CriterionFactory = std::unique_ptr<Criterion> (*)();

std::unique_ptr<Criterion> readPriceRange() {
    auto low = readNumber<std::int64_t>("Minimum total (rub)");
    auto high = readNumber<std::int64_t>("Maximum total (rub)");
    return std::make_unique<PriceRange>(low, high);
}

std::unique_ptr<Criterion> readCategory() {
    return std::make_unique<ByCategory>(readLine("Category"));
}

void printOrder(int id, const Order& order) {
    std::cout << '#' << id << ' ' << order.type() << ", customer #" << order.customerId()
              << ", product #" << order.productId() << ' ' << order.product().name()
              << " (" << order.product().category() << "), total " << order.total() << " rub\n";
}

void printOrders(const ShopQueries& queries, const std::vector<int>& ids) {
    std::cout << "Orders: " << ids.size() << '\n';
    std::for_each(ids.begin(), ids.end(), [&](int id) { printOrder(id, queries.order(id)); });
}
}

int main() {
    using WriteMode = ShopCommands::WriteMode;
    const Options<OrderFactory> types = {
        {"Online order", makeOrder<OnlineOrder>},
        {"Offline order", makeOrder<OfflineOrder>}
    };
    const Options<CriterionFactory> filters = {
        {"Price range", readPriceRange},
        {"Category", readCategory}
    };
    ShopData data;
    ShopCommands commands(data);
    ShopQueries queries(data);

    while (std::cin) {
        std::cout << "\nProducts:  1 Add   2 Find   3 Update   4 Delete\n"
                  << "Customers: 5 Add   6 Find   7 Update   8 Delete\n"
                  << "Orders:    9 Add  10 Find  11 Update  12 Delete\n"
                  << "13 Filter orders   14 Count matches   15 Sum of orders\n"
                  << "16 Top N orders    17 Delete matches   0 Exit\n";
        try {
            int action = readNumber("Action");
            switch (action) {
            case 0: return 0;
            case 1:
            case 3: {
                int id = readNumber("Product ID");
                Product product{readLine("Name"), readLine("Category"), readNumber("Price (rub)")};
                commands.saveProduct(action == 1 ? WriteMode::create : WriteMode::update,
                                     id, std::move(product));
                break;
            }
            case 2: {
                const auto& p = queries.product(readNumber("Product ID"));
                std::cout << p.name() << " (" << p.category() << "), " << p.price() << " rub\n";
                break;
            }
            case 4: commands.removeProduct(readNumber("Product ID")); break;
            case 5:
            case 7: {
                int id = readNumber("Customer ID");
                commands.saveCustomer(action == 5 ? WriteMode::create : WriteMode::update,
                                      id, Customer{readLine("Name")});
                break;
            }
            case 6: std::cout << queries.customer(readNumber("Customer ID")).name() << '\n'; break;
            case 8: commands.removeCustomer(readNumber("Customer ID")); break;
            case 9:
            case 11: {
                int id = readNumber("Order ID");
                int customerId = readNumber("Customer ID");
                int productId = readNumber("Product ID");
                auto factory = choose(types);
                commands.saveOrder(action == 9 ? WriteMode::create : WriteMode::update,
                                   id, customerId, productId, factory);
                break;
            }
            case 10: {
                int id = readNumber("Order ID");
                printOrder(id, queries.order(id));
                break;
            }
            case 12: commands.removeOrder(readNumber("Order ID")); break;
            case 13:
            case 14:
            case 17: {
                const auto factory = choose(filters);
                const auto criterion = factory();
                if (action == 13) printOrders(queries, queries.select(*criterion));
                if (action == 14) std::cout << "Matches: " << queries.count(*criterion) << '\n';
                if (action == 17) std::cout << "Deleted: " << commands.removeMatching(*criterion) << '\n';
                break;
            }
            case 15: std::cout << "Total: " << queries.sum() << " rub\n"; break;
            case 16: {
                int n = readNumber("N");
                if (n < 0) throw std::invalid_argument("N must be nonnegative");
                printOrders(queries, queries.top(n));
                break;
            }
            default: throw std::invalid_argument("Unknown action");
            }
        } catch (const std::exception& error) {
            if (!std::cin) break;
            std::cout << "Error: " << error.what() << '\n';
        }
    }
}
