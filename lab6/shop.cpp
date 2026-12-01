#include "shop.h"
#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <utility>

template<class T>
void ShopData::save(std::map<int, T>& table, WriteMode mode, int id, T value) {
    if (id <= 0) throw std::invalid_argument("ID must be positive");
    switch (mode) {
    case WriteMode::update:
        table.at(id) = std::move(value);
        return;
    case WriteMode::create:
        if (!table.try_emplace(id, std::move(value)).second) {
            throw std::invalid_argument("Duplicate ID");
        }
        return;
    }
    throw std::invalid_argument("Unknown write mode");
}

ShopData::ShopData(ShopData&& other) noexcept :
    products_(std::move(other.products_)), customers_(std::move(other.customers_)),
    orders_(std::move(other.orders_)) {}

ShopData& ShopData::operator=(ShopData&& other) noexcept {
    if (this != &other) {
        products_ = std::move(other.products_);
        customers_ = std::move(other.customers_);
        orders_ = std::move(other.orders_);
    }
    return *this;
}

template<class T>
void ShopData::removeById(std::map<int, T>& table, int id) {
    if (table.erase(id) == 0) throw std::out_of_range("ID not found");
}

void ShopData::saveProduct(WriteMode mode, int id, Product product) {
    product.validate();
    save(products_, mode, id, std::move(product));
}

void ShopData::saveCustomer(WriteMode mode, int id, Customer customer) {
    customer.validate();
    save(customers_, mode, id, std::move(customer));
}

const Product& ShopData::productForOrder(int customerId, int productId) const {
    if (!customers_.contains(customerId)) throw std::out_of_range("Customer not found");
    const auto product = products_.find(productId);
    if (product == products_.end()) throw std::out_of_range("Product not found");
    return product->second;
}

void ShopData::saveOrder(WriteMode mode, int id, int customerId, int productId,
                         std::unique_ptr<const Order> order) {
    const Product& product = productForOrder(customerId, productId);
    if (!order) throw std::invalid_argument("Order is empty");
    if (order->customerId() != customerId || order->productId() != productId ||
        order->product() != product) {
        throw std::invalid_argument("Order contains different customer or product data");
    }
    save(orders_, mode, id, std::move(order));
}

void ShopData::removeProduct(int id) {
    if (std::any_of(orders_.begin(), orders_.end(),
                    [id](const auto& row) { return row.second->productId() == id; })) {
        throw std::logic_error("Product is used by an order");
    }
    removeById(products_, id);
}

void ShopData::removeCustomer(int id) {
    if (std::any_of(orders_.begin(), orders_.end(),
                    [id](const auto& row) { return row.second->customerId() == id; })) {
        throw std::logic_error("Customer is used by an order");
    }
    removeById(customers_, id);
}

void ShopData::removeOrder(int id) { removeById(orders_, id); }

std::size_t ShopData::removeMatching(const Criterion& criterion) {
    std::vector<decltype(orders_)::const_iterator> matches;
    for (auto it = orders_.cbegin(); it != orders_.cend(); ++it) {
        if (criterion.matches(*it->second)) {
            matches.push_back(it);
        }
    }
    for (auto it : matches) {
        orders_.erase(it);
    }
    return matches.size();
}

const Product& ShopData::product(int id) const { return products_.at(id); }
const Customer& ShopData::customer(int id) const { return customers_.at(id); }
const Order& ShopData::order(int id) const { return *orders_.at(id); }

void ShopCommands::saveProduct(WriteMode mode, int id, Product product) {
    data_.saveProduct(mode, id, std::move(product));
}

void ShopCommands::saveCustomer(WriteMode mode, int id, Customer customer) {
    data_.saveCustomer(mode, id, std::move(customer));
}

void ShopCommands::saveOrder(WriteMode mode, int id, int customerId, int productId,
                             OrderFactory factory) {
    const Product product = data_.productForOrder(customerId, productId);
    if (!factory) throw std::invalid_argument("Missing order factory");
    auto order = factory(customerId, productId, product);
    data_.saveOrder(mode, id, customerId, productId, std::move(order));
}

void ShopCommands::removeProduct(int id) { data_.removeProduct(id); }
void ShopCommands::removeCustomer(int id) { data_.removeCustomer(id); }
void ShopCommands::removeOrder(int id) { data_.removeOrder(id); }

std::size_t ShopCommands::removeMatching(const Criterion& criterion) {
    return data_.removeMatching(criterion);
}

const Product& ShopQueries::product(int id) const { return data_.product(id); }
const Customer& ShopQueries::customer(int id) const { return data_.customer(id); }
const Order& ShopQueries::order(int id) const { return data_.order(id); }

std::vector<int> ShopQueries::select(const Criterion& criterion) const {
    std::vector<int> ids;
    for (const auto& [id, order] : data_.orders()) {
        if (criterion.matches(*order)) ids.push_back(id);
    }
    return ids;
}

std::size_t ShopQueries::count(const Criterion& criterion) const {
    return std::ranges::count_if(data_.orders(), [&](const auto& row) {
        return criterion.matches(*row.second);
    });
}

std::int64_t ShopQueries::sum() const {
    const auto orders = data_.orders();
    return std::accumulate(orders.begin(), orders.end(), std::int64_t{0},
                           [](auto total, const auto& row) { return total + row.second->total(); });
}

std::vector<int> ShopQueries::top(std::size_t n) const {
    std::vector<int> ids;
    for (const auto& row : data_.orders()) ids.push_back(row.first);
    n = std::min(n, ids.size());
    std::partial_sort(ids.begin(), ids.begin() + n, ids.end(), [&](int a, int b) {
        const auto first = order(a).total();
        const auto second = order(b).total();
        return first == second ? a < b : first > second;
    });
    ids.resize(n);
    return ids;
}
