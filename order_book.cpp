#include "order_book.hpp"
#include "useful.hpp"

#include <algorithm>

bool OrderBook::isBid(const std::string& entry_type) {
    return entry_type == "Bid" || entry_type == "ImpliedBid" || entry_type == "MarketBestBid";
}

bool OrderBook::isOffer(const std::string& entry_type) {
    return entry_type == "Offer" || entry_type == "ImpliedOffer" || entry_type == "MarketBestOffer";
}

void OrderBook::applyLevelUpdate(std::vector<PriceLevel>& side, const std::string& action, uint8_t level, const PriceLevel& price_level, uint8_t market_depth) {
    if (level == 0 || level >= 127) {
        return;
    }

    const size_t index = static_cast<size_t>(level - 1);

    if (action == "New") {
        const size_t insert_at = std::min(index, side.size());
        side.insert(side.begin() + static_cast<std::ptrdiff_t>(insert_at), price_level);
    } else if (action == "Change" || action == "Overlay") {
        if (index < side.size()) {
            side[index] = price_level;
        } else if (index == side.size()) {
            side.push_back(price_level);
        }
    } else if (action == "Delete") {
        if (index < side.size()) {
            side.erase(side.begin() + static_cast<std::ptrdiff_t>(index));
        }
    } else if (action == "DeleteThru") {
        const size_t erase_count = std::min(static_cast<size_t>(level), side.size());
        side.erase(side.begin(), side.begin() + static_cast<std::ptrdiff_t>(erase_count));
    } else if (action == "DeleteFrom") {
        if (index < side.size()) {
            side.erase(side.begin() + static_cast<std::ptrdiff_t>(index), side.end());
        }
    }

    if (side.size() > market_depth) {
        side.resize(market_depth);
    }
}

std::set<int32_t> OrderBook::applySnapshot(const BookMsg& message) {
    std::set<int32_t> changed;
    const int32_t security_id = message.security_id;
    Book& book = books_[security_id];
    book.bids.clear();
    book.offers.clear();
    if (message.has_last_msg_seq) {
        snapshot_seq_[security_id] = message.last_msg_seq_num_processed;
    }

    std::vector<std::pair<uint8_t, PriceLevel>> bids;
    std::vector<std::pair<uint8_t, PriceLevel>> offers;
    for (const BookLevel& entry : message.entries) {
        if (entry.entry_type.empty() || !entry.has_price_level) {
            continue;
        }
        const int price_level_value = entry.price_level;
        if (price_level_value <= 0 || price_level_value > 255) {
            continue;
        }
        const uint8_t price_level = static_cast<uint8_t>(price_level_value);

        if (isBid(entry.entry_type)) {
            bids.push_back({price_level, entry.level});
        } else if (isOffer(entry.entry_type)) {
            offers.push_back({price_level, entry.level});
        }
    }

    std::sort(bids.begin(), bids.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::sort(offers.begin(), offers.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (const auto& level : bids) {
        if (level.first > book.market_depth && level.first < 127) {
            book.market_depth = level.first;
        }
        book.bids.push_back(level.second);
    }
    for (const auto& level : offers) {
        if (level.first > book.market_depth && level.first < 127) {
            book.market_depth = level.first;
        }
        book.offers.push_back(level.second);
    }
    if (book.bids.size() > book.market_depth) {
        book.bids.resize(book.market_depth);
    }
    if (book.offers.size() > book.market_depth) {
        book.offers.resize(book.market_depth);
    }

    changed.insert(security_id);
    return changed;
}

std::set<int32_t> OrderBook::apply(const BookMsg& message) {
    std::set<int32_t> changed;
    if (message.template_id == 52) {
        return applySnapshot(message);
    }
    if (message.template_id != 46) {
        return changed;
    }

    uint32_t packet_seq = message.msg_seq_num;
    for (const BookLevel& entry : message.entries) {
        if (entry.entry_type.empty()) {
            continue;
        }
        const auto seq = snapshot_seq_.find(entry.security_id);
        if (seq != snapshot_seq_.end() && packet_seq <= seq->second) {
            continue;
        }

        Book& book = books_[entry.security_id];
        changed.insert(entry.security_id);

        if (entry.entry_type == "BookReset") {
            book.bids.clear();
            book.offers.clear();
            continue;
        }
        if (!entry.has_price_level) {
            continue;
        }

        const uint8_t price_level = entry.price_level;
        if (price_level > book.market_depth && price_level < 127) {
            book.market_depth = price_level;
        }

        if (isBid(entry.entry_type)) {
            applyLevelUpdate(book.bids, entry.action, price_level, entry.level, book.market_depth);
        } else if (isOffer(entry.entry_type)) {
            applyLevelUpdate(book.offers, entry.action, price_level, entry.level, book.market_depth);
        }
    }

    return changed;
}

void OrderBook::appendSide(std::string& out, bool& first, const char* key, const std::vector<PriceLevel>& side, size_t depth) const {
    put_key(out, first, key);
    out.push_back('[');
    bool entry_first = true;
    const size_t count = std::min(depth, side.size());
    for (size_t i = 0; i < count; ++i) {
        if (!entry_first) out.push_back(',');
        entry_first = false;
        out.push_back('{');
        bool f = true;
        const PriceLevel& level = side[i];
        put_int(out, f, "Level", static_cast<int64_t>(i + 1));
        put_double(out, f, "MDEntryPx", level.price);
        put_int(out, f, "MDEntrySize", level.size);
        put_int(out, f, "NumberOfOrders", level.number_of_orders);
        put_int(out, f, "TradeableSize", level.tradeable_size);
        out.push_back('}');
    }
    out.push_back(']');
}

std::string OrderBook::snapshot(int32_t security_id, const BookMsg& source, size_t depth) const {
    std::string result;
    bool first = true;
    result.push_back('{');

    const auto it = books_.find(security_id);
    static const std::vector<PriceLevel> empty;
    const std::vector<PriceLevel>& bids = (it == books_.end()) ? empty : it->second.bids;
    const std::vector<PriceLevel>& offers = (it == books_.end()) ? empty : it->second.offers;
    appendSide(result, first, "Bids", bids, depth);

    uint32_t msg_seq_num = source.msg_seq_num;
    if (source.has_last_msg_seq) {
        msg_seq_num = source.last_msg_seq_num_processed;
    }
    put_uint(result, first, "MsgSeqNum", msg_seq_num);
    put_int(result, first, "Num", source.num);
    appendSide(result, first, "Offers", offers, depth);
    put_int(result, first, "SecurityID", security_id);
    put_str(result, first, "SendingTime", source.sending_time);
    put_str(result, first, "TransactTime", source.transact_time);
    result.push_back('}');
    return result;
}
