#ifndef ORDER_BOOK_HPP
#define ORDER_BOOK_HPP

#include "json.hpp"
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

using json = nlohmann::json;

struct PriceLevel {
    double price = 0.0;
    int64_t size = 0;
    int64_t number_of_orders = 0;
    int64_t tradeable_size = 0;
};

class OrderBook {
public:
    std::set<int32_t> apply(const json& message);
    json snapshot(int32_t security_id, const json& source, size_t depth = 10) const;

private:
    struct Book {
        std::vector<PriceLevel> bids;
        std::vector<PriceLevel> offers;
    };

    std::map<int32_t, Book> books_;

    static PriceLevel levelFromEntry(const json& entry);
    static json sideToJson(const std::vector<PriceLevel>& side, size_t depth);
    static bool isBookUpdate(const json& message);
    static bool isBid(const std::string& entry_type);
    static bool isOffer(const std::string& entry_type);
    static void applyLevelUpdate(std::vector<PriceLevel>& side, const std::string& action, uint8_t level, const PriceLevel& price_level);
};

#endif
