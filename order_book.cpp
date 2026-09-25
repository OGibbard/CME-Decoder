#include "order_book.hpp"

#include <algorithm>

bool OrderBook::isBookUpdate(const json& message) {
    return message.contains("TemplateID") &&
           message["TemplateID"].is_number_integer() &&
           message["TemplateID"].get<int>() == 46 &&
           message.contains("MDEntries") &&
           message["MDEntries"].is_array();
}

bool OrderBook::isBid(const std::string& entry_type) {
    return entry_type == "Bid" || entry_type == "ImpliedBid" || entry_type == "MarketBestBid";
}

bool OrderBook::isOffer(const std::string& entry_type) {
    return entry_type == "Offer" || entry_type == "ImpliedOffer" || entry_type == "MarketBestOffer";
}

PriceLevel OrderBook::levelFromEntry(const json& entry) {
    PriceLevel level;
    if (entry.contains("MDEntryPx") && entry["MDEntryPx"].is_number()) {
        level.price = entry["MDEntryPx"].get<double>();
    }
    if (entry.contains("MDEntrySize") && entry["MDEntrySize"].is_number_integer()) {
        level.size = entry["MDEntrySize"].get<int64_t>();
    }
    if (entry.contains("NumberOfOrders") && entry["NumberOfOrders"].is_number_integer()) {
        level.number_of_orders = entry["NumberOfOrders"].get<int64_t>();
    }
    if (entry.contains("TradeableSize") && entry["TradeableSize"].is_number_integer()) {
        level.tradeable_size = entry["TradeableSize"].get<int64_t>();
    }
    return level;
}

void OrderBook::applyLevelUpdate(std::vector<PriceLevel>& side, const std::string& action, uint8_t level, const PriceLevel& price_level) {
    if (level == 0) {
        return;
    }

    const size_t index = static_cast<size_t>(level - 1);

    if (action == "New") {
        const size_t insert_at = std::min(index, side.size());
        side.insert(side.begin() + static_cast<std::ptrdiff_t>(insert_at), price_level);
        return;
    }

    if (action == "Change" || action == "Overlay") {
        if (index >= side.size()) {
            side.resize(index + 1);
        }
        side[index] = price_level;
        return;
    }

    if (action == "Delete") {
        if (index < side.size()) {
            side.erase(side.begin() + static_cast<std::ptrdiff_t>(index));
        }
        return;
    }

    if (action == "DeleteThru") {
        const size_t erase_count = std::min(static_cast<size_t>(level), side.size());
        side.erase(side.begin(), side.begin() + static_cast<std::ptrdiff_t>(erase_count));
        return;
    }

    if (action == "DeleteFrom") {
        if (index < side.size()) {
            side.erase(side.begin() + static_cast<std::ptrdiff_t>(index), side.end());
        }
    }
}

std::set<int32_t> OrderBook::apply(const json& message) {
    std::set<int32_t> changed;
    if (!isBookUpdate(message)) {
        return changed;
    }

    for (const auto& entry : message["MDEntries"]) {
        if (!entry.contains("SecurityID") || !entry["SecurityID"].is_number_integer()) {
            continue;
        }
        if (!entry.contains("MDEntryType") || !entry["MDEntryType"].is_string()) {
            continue;
        }

        const int32_t security_id = entry["SecurityID"].get<int32_t>();
        const std::string entry_type = entry["MDEntryType"].get<std::string>();
        const std::string action = entry.value("MDUpdateAction", "Unknown");

        Book& book = books_[security_id];
        changed.insert(security_id);

        if (entry_type == "BookReset") {
            book.bids.clear();
            book.offers.clear();
            continue;
        }

        if (!entry.contains("MDPriceLevel") || !entry["MDPriceLevel"].is_number_unsigned()) {
            continue;
        }

        const uint8_t price_level = entry["MDPriceLevel"].get<uint8_t>();
        const PriceLevel level = levelFromEntry(entry);

        if (isBid(entry_type)) {
            applyLevelUpdate(book.bids, action, price_level, level);
        } else if (isOffer(entry_type)) {
            applyLevelUpdate(book.offers, action, price_level, level);
        }
    }

    return changed;
}

json OrderBook::sideToJson(const std::vector<PriceLevel>& side, size_t depth) {
    json result = json::array();
    const size_t count = std::min(depth, side.size());

    for (size_t i = 0; i < count; ++i) {
        const PriceLevel& level = side[i];
        result.push_back({
            {"Level", i + 1},
            {"MDEntryPx", level.price},
            {"MDEntrySize", level.size},
            {"NumberOfOrders", level.number_of_orders},
            {"TradeableSize", level.tradeable_size}
        });
    }

    return result;
}

json OrderBook::snapshot(int32_t security_id, const json& source, size_t depth) const {
    json result;
    result["Num"] = source.value("Num", 0);
    result["MsgSeqNum"] = source.value("MsgSeqNum", 0);
    result["SendingTime"] = source.value("SendingTime", "");
    result["TransactTime"] = source.value("TransactTime", "");
    result["SecurityID"] = security_id;

    const auto it = books_.find(security_id);
    if (it == books_.end()) {
        result["Bids"] = json::array();
        result["Offers"] = json::array();
        return result;
    }

    result["Bids"] = sideToJson(it->second.bids, depth);
    result["Offers"] = sideToJson(it->second.offers, depth);
    return result;
}
