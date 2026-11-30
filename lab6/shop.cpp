#include "shop.h"
#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace {
template<class T>
void save(std::map<int, T>& table, WriteMode mode, int id, T value) {
    if (id <= 0) throw std::invalid_argument("ID must be positive");
    if (mode == WriteMode::update) {
        table.at(id) = std::move(value);
    } else if (!table.try_emplace(id, std::move(value)).second) {
        throw std::invalid_argument("Duplicate ID");
    }
}

template<class T>
void removeById(std::map<int, T>& table, int id) {
    if (table.erase(id) == 0) throw std::out_of_range("ID not found");
}
}

void ShopCommands::saveProduct(WriteMode mode, int id, Product product) {
    if (product.name.empty() || product.category.empty() || product.price < 0) {
        throw std::invalid_argument("Product needs a name, category and nonnegative price");
    }
    save(data_.products, mode, id, std::move(product));
}

void ShopCommands::saveCustomer(WriteMode mode, int id, Customer customer) {
    if (customer.name.empty()) throw std::invalid_argument("Customer name is empty");
    save(data_.customers, mode, id, std::move(customer));
}

void ShopCommands::saveOrder(WriteMode mode, int id, int customerId, int productId,
                             OrderFactory factory) {
    if (!data_.customers.contains(customerId)) throw std::out_of_range("Customer not found");
    if (!data_.products.contains(productId)) throw std::out_of_range("Product not found");
    if (!factory) throw std::invalid_argument("Missing order factory");
    auto order = factory(customerId, productId, data_.products.at(productId));
    if (!order) throw std::invalid_argument("Factory returned an empty order");
    save(data_.orders, mode, id, std::move(order));
}

void ShopCommands::removeProduct(int id) {
    if (std::any_of(data_.orders.begin(), data_.orders.end(),
                    [id](const auto& row) { return row.second->productId == id; })) {
        throw std::logic_error("Product is used by an order");
    }
    removeById(data_.products, id);
}

void ShopCommands::removeCustomer(int id) {
    if (std::any_of(data_.orders.begin(), data_.orders.end(),
                    [id](const auto& row) { return row.second->customerId == id; })) {
        throw std::logic_error("Customer is used by an order");
    }
    removeById(data_.customers, id);
}

void ShopCommands::removeOrder(int id) { removeById(data_.orders, id); }

std::size_t ShopCommands::removeMatching(const Criterion& criterion) {
    return std::erase_if(data_.orders, [&](const auto& row) {
        return criterion.matches(*row.second);
    });
}

const Product& ShopQueries::product(int id) const { return data_.products.at(id); }
const Customer& ShopQueries::customer(int id) const { return data_.customers.at(id); }
const Order& ShopQueries::order(int id) const { return *data_.orders.at(id); }

std::vector<int> ShopQueries::select(const Criterion& criterion) const {
    std::vector<int> ids;
    for (const auto& [id, order] : data_.orders) {
        if (criterion.matches(*order)) ids.push_back(id);
    }
    return ids;
}

std::size_t ShopQueries::count(const Criterion& criterion) const {
    return std::count_if(data_.orders.begin(), data_.orders.end(), [&](const auto& row) {
        return criterion.matches(*row.second);
    });
}

std::int64_t ShopQueries::sum() const {
    return std::accumulate(data_.orders.begin(), data_.orders.end(), std::int64_t{0},
                           [](auto total, const auto& row) { return total + row.second->total(); });
}

std::vector<int> ShopQueries::top(std::size_t n) const {
    std::vector<int> ids;
    for (const auto& row : data_.orders) ids.push_back(row.first);
    n = std::min(n, ids.size());
    std::partial_sort(ids.begin(), ids.begin() + n, ids.end(), [&](int a, int b) {
        const auto first = order(a).total();
        const auto second = order(b).total();
        return first == second ? a < b : first > second;
    });
    ids.resize(n);
    return ids;
}
