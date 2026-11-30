#include "shop.h"
#include <iostream>

int main() {
    using WriteMode = ShopCommands::WriteMode;

    ShopData data;
    ShopCommands commands(data);
    const ShopQueries queries(data);

    commands.saveProduct(WriteMode::create, 1, Product{"Dune", "Books", 500});
    commands.saveProduct(WriteMode::create, 2, Product{"Cup", "Home", 100});
    commands.saveCustomer(WriteMode::create, 1, Customer{"Alex"});
    commands.saveOrder(WriteMode::create, 1, 1, 1, makeOrder<OnlineOrder>);
    commands.saveOrder(WriteMode::create, 2, 1, 2, makeOrder<OfflineOrder>);

    for (int id : queries.top(2)) {
        const Order& order = queries.order(id);
        std::cout << '#' << id << ' ' << order.type() << ' ' << order.product().name()
                  << ": " << order.total() << " rub\n";
    }

    std::cout << "Total: " << queries.sum() << " rub\n"
              << "Orders in Books: " << queries.count(ByCategory("Books")) << '\n'
              << "Orders costing 500-700 rub: " << queries.count(PriceRange(500, 700)) << '\n';
}
