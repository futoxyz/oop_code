#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

struct Product {
    std::string name;
    std::string category;
    int price;
};

struct Customer {
    std::string name;
};

class Order {
public:
    Order(int customerId, int productId, const Product& product);
    virtual ~Order() = default;
    virtual std::string_view type() const = 0;
    virtual std::int64_t total() const = 0;

    const int customerId;
    const int productId;
    const Product product;
};

class OnlineOrder : public Order {
public:
    using Order::Order;
    std::string_view type() const override;
    std::int64_t total() const override;
};

class OfflineOrder : public Order {
public:
    using Order::Order;
    std::string_view type() const override;
    std::int64_t total() const override;
};

using OrderFactory = std::unique_ptr<Order> (*)(int, int, const Product&);

template<class T>
std::unique_ptr<Order> makeOrder(int customerId, int productId, const Product& product) {
    return std::make_unique<T>(customerId, productId, product);
}

class Criterion {
public:
    virtual ~Criterion() = default;
    virtual bool matches(const Order& order) const = 0;
};

class PriceRange : public Criterion {
public:
    PriceRange(std::int64_t low, std::int64_t high);
    bool matches(const Order& order) const override;
private:
    std::int64_t low_;
    std::int64_t high_;
};

class ByCategory : public Criterion {
public:
    explicit ByCategory(std::string category);
    bool matches(const Order& order) const override;
private:
    std::string category_;
};
