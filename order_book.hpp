#ifndef ORDER_BOOK_HPP
#define ORDER_BOOK_HPP

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

struct PriceLevel {
    double price = 0.0;
    int64_t size = 0;
    int64_t number_of_orders = 0;
    int64_t tradeable_size = 0;
};

struct BookLevel {
    int32_t security_id = 0;
    std::string entry_type;
    std::string action;
    bool has_price_level = false;
    uint8_t price_level = 0;
    PriceLevel level;
};

// Stand-in for the decoded message the book used to read back out of JSON.
struct BookMsg {
    int num = 0;
    int template_id = 0;
    uint32_t msg_seq_num = 0;
    uint32_t last_msg_seq_num_processed = 0;
    bool has_last_msg_seq = false;
    int32_t security_id = 0;
    std::string sending_time;
    std::string transact_time;
    std::vector<BookLevel> entries;
};

class OrderBook {
public:
    std::set<int32_t> apply(const BookMsg& message);
    std::set<int32_t> applySnapshot(const BookMsg& message);
    std::string snapshot(int32_t security_id, const BookMsg& source, size_t depth = 10) const;

private:
    struct Book {
        std::vector<PriceLevel> bids;
        std::vector<PriceLevel> offers;
        uint8_t market_depth = 3;
    };

    std::map<int32_t, Book> books_;
    std::map<int32_t, uint32_t> snapshot_seq_;

    static bool isBid(const std::string& entry_type);
    static bool isOffer(const std::string& entry_type);
    static void applyLevelUpdate(std::vector<PriceLevel>& side, const std::string& action, uint8_t level, const PriceLevel& price_level, uint8_t market_depth);
    void appendSide(std::string& out, bool& first, const char* key, const std::vector<PriceLevel>& side, size_t depth) const;
};

#endif
