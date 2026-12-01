#pragma once
#include "order.h"
#include <map>
#include <ranges>
#include <vector>
#include <memory>

class ShopData;

class ShopCommands final {
public:
    enum class WriteMode { create, update };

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

class ShopData final {
public:
    using WriteMode = ShopCommands::WriteMode;

    ShopData() = default;
    ShopData(const ShopData&) = delete;
    ShopData& operator=(const ShopData&) = delete;
    ShopData(ShopData&& other) noexcept;
    ShopData& operator=(ShopData&& other) noexcept;

    void saveProduct(WriteMode mode, int id, Product product);
    void saveCustomer(WriteMode mode, int id, Customer customer);
    void saveOrder(WriteMode mode, int id, int customerId, int productId,
                   std::unique_ptr<const Order> order);
    void removeProduct(int id);
    void removeCustomer(int id);
    void removeOrder(int id);
    std::size_t removeMatching(const Criterion& criterion);

    const Product& product(int id) const;
    const Customer& customer(int id) const;
    const Order& order(int id) const;
    const Product& productForOrder(int customerId, int productId) const;
    auto orders() const noexcept {
        return std::ranges::subrange(orders_.cbegin(), orders_.cend());
    }
private:
    template<class T>
    static void save(std::map<int, T>& table, WriteMode mode, int id, T value);

    template<class T>
    static void removeById(std::map<int, T>& table, int id);

    std::map<int, Product> products_;
    std::map<int, Customer> customers_;
    std::map<int, std::unique_ptr<const Order>> orders_;
};

class ShopQueries final {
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
