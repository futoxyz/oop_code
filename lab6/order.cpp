#include "order.h"
#include <stdexcept>
#include <utility>

Order::Order(int customerId, int productId, const Product& product)
    : customerId(customerId), productId(productId), product(product) {}

std::string_view OnlineOrder::type() const { return "online"; }
std::int64_t OnlineOrder::total() const {
    return static_cast<std::int64_t>(product.price) + 200;
}

std::string_view OfflineOrder::type() const { return "offline"; }
std::int64_t OfflineOrder::total() const { return product.price; }

PriceRange::PriceRange(std::int64_t low, std::int64_t high) : low_(low), high_(high) {
    if (low < 0 || low > high) {
        throw std::invalid_argument("Invalid price range");
    }
}

bool PriceRange::matches(const Order& order) const {
    const auto price = order.total();
    return low_ <= price && price <= high_;
}

ByCategory::ByCategory(std::string category) : category_(std::move(category)) {}
bool ByCategory::matches(const Order& order) const {
    return order.product.category == category_;
}
