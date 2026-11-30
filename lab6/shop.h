#pragma once
#include "order.h"
#include <map>
#include <vector>

struct ShopData {
    std::map<int, Product> products;
    std::map<int, Customer> customers;
    std::map<int, std::unique_ptr<Order>> orders;
};

enum class WriteMode { create, update };

class ShopCommands {
public:
    explicit ShopCommands(ShopData& data) : data_(data) {}
    void saveProduct(WriteMode mode, int id, Product product);
    void saveCustomer(WriteMode mode, int id, Customer customer);
    void saveOrder(WriteMode mode, int id, int customerId, int productId, OrderFactory factory);
    void removeProduct(int id);
    void removeCustomer(int id);
    void removeOrder(int id);
    std::size_t removeMatching(const Criterion& criterion);
private:
    ShopData& data_;
};

class ShopQueries {
public:
    explicit ShopQueries(const ShopData& data) : data_(data) {}
    const Product& product(int id) const;
    const Customer& customer(int id) const;
    const Order& order(int id) const;
    std::vector<int> select(const Criterion& criterion) const;
    std::size_t count(const Criterion& criterion) const;
    std::int64_t sum() const;
    std::vector<int> top(std::size_t n) const;
private:
    const ShopData& data_;
};
