#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

class Product final {
public:
    Product(std::string name, std::string category, int price);
    const std::string& name() const noexcept { return name_; }
    const std::string& category() const noexcept { return category_; }
    int price() const noexcept { return price_; }
    bool operator==(const Product&) const = default;
    void validate() const;
private:
    std::string name_;
    std::string category_;
    int price_;
};

class Customer final {
public:
    explicit Customer(std::string name);
    const std::string& name() const noexcept { return name_; }
    void validate() const;
private:
    std::string name_;
};

class Order {
public:
    Order(int customerId, int productId, const Product& product);
    virtual ~Order() = default;
    virtual std::string_view type() const = 0;
    virtual std::int64_t total() const = 0;

    int customerId() const noexcept { return customerId_; }
    int productId() const noexcept { return productId_; }
    const Product& product() const noexcept { return product_; }
private:
    const int customerId_;
    const int productId_;
    const Product product_;
};

class OnlineOrder final : public Order {
public:
    using Order::Order;
    std::string_view type() const override;
    std::int64_t total() const override;
};

class OfflineOrder final : public Order {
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

class PriceRange final : public Criterion {
public:
    PriceRange(std::int64_t low, std::int64_t high);
    bool matches(const Order& order) const override;
private:
    std::int64_t low_;
    std::int64_t high_;
};

class ByCategory final : public Criterion {
public:
    explicit ByCategory(std::string category);
    bool matches(const Order& order) const override;
private:
    std::string category_;
};
