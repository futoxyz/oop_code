#include "order.h"
#include <stdexcept>
#include <utility>

static double eps_ = 1e-9;


Product::Product(std::string name, std::string category, double price)
    : name_(std::move(name)), category_(std::move(category)), price_(price) {
    validate();
}

void Product::validate() const {
    if (name_.empty() || category_.empty() || price_ < eps_) {
        throw std::invalid_argument("Product needs a name, category and nonnegative price");
    }
}

Customer::Customer(std::string name) : name_(std::move(name)) {
    validate();
}

void Customer::validate() const {
    if (name_.empty()) throw std::invalid_argument("Customer name is empty");
}

Order::Order(int customerId, int productId, const Product& product)
    : customerId_(customerId), productId_(productId), product_(product) {}

std::string_view OnlineOrder::type() const { return "online"; }
std::int64_t OnlineOrder::total() const {
    return static_cast<std::int64_t>(product().price()) + 200;
}

std::string_view OfflineOrder::type() const { return "offline"; }
std::int64_t OfflineOrder::total() const { return product().price(); }

PriceRange::PriceRange(double low, double high) : low_(low), high_(high) {
    if (low < eps_ || low > high - eps_) {
        throw std::invalid_argument("Invalid price range");
    }
}

bool PriceRange::matches(const Order& order) const {
    const auto price = order.total();
    return low_ - eps_ < price && price < high_ + eps_;
}

ByCategory::ByCategory(std::string category) : category_(std::move(category)) {}
bool ByCategory::matches(const Order& order) const {
    return order.product().category() == category_;
}
