#include "shop.h"
#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>
#include <utility>

class ShopTest : public ::testing::Test {
protected:
    using WriteMode = ShopCommands::WriteMode;
    ShopData data;
    ShopCommands commands{data};
    ShopQueries queries{data};

    void SetUp() override {
        commands.saveProduct(WriteMode::create, 1, {"Dune", "Books", 500});
        commands.saveProduct(WriteMode::create, 2, {"Cup", "Home", 100});
        commands.saveCustomer(WriteMode::create, 1, Customer{"Alex"});
    }

    void addOrders() {
        commands.saveOrder(WriteMode::create, 1, 1, 1, makeOrder<OnlineOrder>);
        commands.saveOrder(WriteMode::create, 2, 1, 2, makeOrder<OfflineOrder>);
        commands.saveOrder(WriteMode::create, 3, 1, 1, makeOrder<OfflineOrder>);
    }
};

TEST_F(ShopTest, products_and_customers_can_be_updated) {
    commands.saveProduct(WriteMode::update, 1, {"Solaris", "Books", 350});
    commands.saveCustomer(WriteMode::update, 1, Customer{"Sam Lee"});
    EXPECT_EQ(queries.product(1).name(), "Solaris");
    EXPECT_EQ(queries.customer(1).name(), "Sam Lee");
}

TEST_F(ShopTest, duplicate_id_preserves_product) {
    EXPECT_THROW(commands.saveProduct(WriteMode::create, 1, {"Other", "Home", 10}), std::invalid_argument);
    EXPECT_EQ(queries.product(1).price(), 500);
}

TEST_F(ShopTest, validation_rejects_invalid_inputs) {
    EXPECT_THROW(Product("", "Office", 10), std::invalid_argument);
    EXPECT_THROW(Product("Pen", "", 10), std::invalid_argument);
    EXPECT_THROW(commands.saveProduct(WriteMode::create, 3, {"Pen", "Office", -1}), std::invalid_argument);
    EXPECT_THROW(commands.saveCustomer(WriteMode::create, 2, Customer{""}), std::invalid_argument);
    EXPECT_THROW(commands.saveCustomer(WriteMode::create, 0, Customer{"Sam"}), std::invalid_argument);
    EXPECT_THROW(queries.product(3), std::out_of_range);
}

TEST_F(ShopTest, missing_record_cannot_be_updated_or_deleted) {
    EXPECT_THROW(commands.saveCustomer(WriteMode::update, 9, Customer{"Sam"}), std::out_of_range);
    EXPECT_THROW(commands.removeOrder(9), std::out_of_range);
    EXPECT_THROW(queries.customer(9), std::out_of_range);
}

TEST_F(ShopTest, kinds_calculate_different_totals) {
    addOrders();
    EXPECT_EQ(queries.order(1).total(), 700);
    EXPECT_EQ(queries.order(3).total(), 500);
}

TEST_F(ShopTest, order_requires_existing_customer_and_product) {
    EXPECT_THROW(commands.saveOrder(WriteMode::create, 4, 8, 1, makeOrder<OnlineOrder>), std::out_of_range);
    EXPECT_THROW(commands.saveOrder(WriteMode::create, 4, 1, 8, makeOrder<OnlineOrder>), std::out_of_range);
    EXPECT_THROW(queries.order(4), std::out_of_range);
}

TEST_F(ShopTest, updating_order_replaces_its_kind_and_product) {
    addOrders();
    commands.saveOrder(WriteMode::update, 1, 1, 2, makeOrder<OfflineOrder>);
    EXPECT_EQ(queries.order(1).productId(), 2);
    EXPECT_EQ(queries.order(1).type(), "offline");
    EXPECT_EQ(queries.order(1).total(), 100);
}

TEST_F(ShopTest, failed_update_keeps_original_order) {
    addOrders();
    EXPECT_THROW(commands.saveOrder(WriteMode::update, 1, 4, 2, makeOrder<OfflineOrder>), std::out_of_range);
    EXPECT_EQ(queries.order(1).total(), 700);
}

TEST_F(ShopTest, factory_cannot_replace_customer_or_product_data) {
    addOrders();
    const OrderFactory wrongCustomer = [](int, int productId, const Product& product)
        -> std::unique_ptr<Order> {
        return std::make_unique<OfflineOrder>(99, productId, product);
    };
    const OrderFactory wrongProduct = [](int customerId, int productId, const Product& product)
        -> std::unique_ptr<Order> {
        return std::make_unique<OfflineOrder>(
            customerId, productId, Product(product.name(), product.category(), 0));
    };
    EXPECT_THROW(commands.saveOrder(WriteMode::update, 1, 1, 1, wrongCustomer), std::invalid_argument);
    EXPECT_THROW(commands.saveOrder(WriteMode::update, 1, 1, 1, wrongProduct), std::invalid_argument);
    EXPECT_EQ(queries.order(1).customerId(), 1);
    EXPECT_EQ(queries.order(1).total(), 700);
}

TEST_F(ShopTest, direct_storage_write_checks_order_links) {
    addOrders();
    auto order = std::make_unique<OfflineOrder>(99, 1, data.product(1));
    EXPECT_THROW(data.saveOrder(WriteMode::update, 1, 1, 1, std::move(order)), std::invalid_argument);
    EXPECT_EQ(queries.order(1).customerId(), 1);
    EXPECT_EQ(queries.order(1).total(), 700);
}

TEST_F(ShopTest, order_keeps_product_price_and_category) {
    addOrders();
    commands.saveProduct(WriteMode::update, 1, {"Dune", "Sale", 10});
    EXPECT_EQ(queries.order(1).total(), 700);
    EXPECT_EQ(queries.count(ByCategory("Books")), 2u);
}

TEST_F(ShopTest, price_filter_includes_both_bounds) {
    addOrders();
    EXPECT_EQ(queries.select(PriceRange(100, 500)), (std::vector<int>{2, 3}));
    EXPECT_EQ(queries.count(PriceRange(700, 700)), 1u);
    EXPECT_THROW(PriceRange(10, 9), std::invalid_argument);
}

TEST_F(ShopTest, category_filter_and_missing_matches) {
    addOrders();
    EXPECT_EQ(queries.select(ByCategory("Books")), (std::vector<int>{1, 3}));
    EXPECT_TRUE(queries.select(ByCategory("Music")).empty());
}

TEST_F(ShopTest, sum_uses_wide_integer) {
    const int max = std::numeric_limits<int>::max();
    commands.saveProduct(WriteMode::update, 1, {"Rare", "Books", max});
    addOrders();
    EXPECT_EQ(queries.sum(), 2LL * max + 300);
}

TEST_F(ShopTest, top_orders_handle_ties_and_limits) {
    addOrders();
    commands.saveOrder(WriteMode::create, 4, 1, 1, makeOrder<OnlineOrder>);
    EXPECT_TRUE(queries.top(0).empty());
    EXPECT_EQ(queries.top(2), (std::vector<int>{1, 4}));
    EXPECT_EQ(queries.top(8), (std::vector<int>{1, 4, 3, 2}));
}

TEST_F(ShopTest, conditional_removal_only_deletes_matches) {
    addOrders();
    EXPECT_EQ(commands.removeMatching(ByCategory("Books")), 2u);
    EXPECT_EQ(commands.removeMatching(ByCategory("Books")), 0u);
    EXPECT_EQ(queries.top(9), (std::vector<int>{2}));
}

TEST_F(ShopTest, throwing_criterion_leaves_all_orders_in_place) {
    class FailingCriterion : public Criterion {
    public:
        bool matches(const Order& order) const override {
            if (order.total() == 100) throw std::runtime_error("Filter failed");
            return true;
        }
    };

    addOrders();
    EXPECT_THROW(commands.removeMatching(FailingCriterion{}), std::runtime_error);
    EXPECT_EQ(queries.top(3), (std::vector<int>{1, 3, 2}));
}

TEST_F(ShopTest, linked_rows_can_be_deleted_after_the_order) {
    commands.saveOrder(WriteMode::create, 1, 1, 1, makeOrder<OfflineOrder>);
    EXPECT_THROW(commands.removeProduct(1), std::logic_error);
    EXPECT_THROW(commands.removeCustomer(1), std::logic_error);
    commands.removeOrder(1);
    commands.removeProduct(1);
    commands.removeCustomer(1);
    EXPECT_THROW(queries.product(1), std::out_of_range);
    EXPECT_THROW(queries.customer(1), std::out_of_range);
}

TEST_F(ShopTest, empty_shop_queries) {
    EXPECT_TRUE(queries.top(3).empty());
    EXPECT_EQ(queries.sum(), 0);
    EXPECT_EQ(queries.count(ByCategory("Books")), 0u);
}

TEST_F(ShopTest, custom_order_and_criterion_use_existing_services) {
    class GiftOrder : public Order {
    public:
        using Order::Order;
        std::string_view type() const override { return "gift"; }
        std::int64_t total() const override { return 0; }
    };
    class ByCustomer : public Criterion {
    public:
        bool matches(const Order& order) const override { return order.customerId() == 1; }
    };
    commands.saveOrder(WriteMode::create, 1, 1, 1, makeOrder<GiftOrder>);
    EXPECT_EQ(queries.order(1).total(), 0);
    EXPECT_EQ(queries.select(ByCustomer{}), (std::vector<int>{1}));
}
