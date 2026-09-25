#include "decode_functions.hpp"
#include "useful.hpp"
#include <cstring>
#include <iostream>
#include <cmath>

// Special null values
const int32_t NULL_INT32 = 2147483647;
const int64_t NULL_INT64 = 9223372036854775807LL;
const uint64_t NULL_UINT64 = 18446744073709551615ULL;
const uint32_t NULL_UINT32 = 4294967295U;

void parseMatchEventIndicator(uint8_t bitfield, json& result) {
    for (int k = 0; k < 8; ++k) {
        if (bitfield & (1 << k)) {
            auto it = match_event_indicator.find(k);
            if (it != match_event_indicator.end()) {
                result[it->second] = true;
            }
        }
    }
}

json decode30(const uint8_t* message, size_t /*length*/) {
    json result;
    uint64_t ts = readLE<uint64_t>(message, 0);
    result["TransactTime"] = datetimeFromNano(ts).first;
    
    char secGroup[7] = {0};
    std::memcpy(secGroup, message + 8, 6);
    result["SecurityGroup"] = std::string(secGroup);
    
    char asset[7] = {0};
    std::memcpy(asset, message + 14, 6);
    result["Asset"] = std::string(asset);
    
    result["SecurityID"] = readLE<int32_t>(message, 20);
    result["TradeDate"] = readLE<uint16_t>(message, 24);
    result["MatchEventIndicator"] = message[26];
    result["SecurityTradingStatus"] = message[27];
    result["HaltReason"] = message[28];
    result["SecurityTradingEvent"] = message[29];
    return result;
}

json decode37(const uint8_t* message, size_t /*length*/) {
    json result;
    uint64_t ts = readLE<uint64_t>(message, 0);
    result["TransactTime"] = datetimeFromNano(ts).first;
    
    parseMatchEventIndicator(message[8], result);
    
    result["MDEntriesBlockLength"] = readLE<uint16_t>(message, 11);
    uint8_t num_md_entries = message[13];
    result["NoMDEntries"] = num_md_entries;
    
    result["MDEntries"] = json::array();
    
    size_t cursor = 14;
    size_t md_entry_block_size = 16;
    
    for (int i = 0; i < num_md_entries; ++i) {
        json current_entry;
        const uint8_t* entry_data = message + cursor;
        
        int32_t mantissa = readLE<int32_t>(entry_data, 0);
        if (mantissa != NULL_INT32) current_entry["MDEntrySize"] = mantissa;
        else current_entry["MDEntrySize"] = nullptr;
        
        current_entry["SecurityID"] = readLE<int32_t>(entry_data, 4);
        current_entry["RptSeq"] = readLE<uint32_t>(entry_data, 8);
        
        uint8_t action_val = entry_data[12];
        auto it = MDUpdateAction.find(action_val);
        current_entry["MDUpdateAction"] = (it != MDUpdateAction.end()) ? it->second : "Unknown (" + std::to_string(action_val) + ")";
        
        current_entry["MDEntryType"] = "Electronic Volume";
        
        result["MDEntries"].push_back(current_entry);
        cursor += md_entry_block_size;
    }
    
    return result;
}

json decode46(const uint8_t* message, size_t /*length*/) {
    json result;
    uint64_t ts = readLE<uint64_t>(message, 0);
    result["TransactTime"] = datetimeFromNano(ts).first;
    
    parseMatchEventIndicator(message[8], result);
    
    result["MDEntriesBlockLength"] = readLE<uint16_t>(message, 11);
    uint8_t num_md_entries = message[13];
    result["NoMDEntries"] = num_md_entries;
    
    result["MDEntries"] = json::array();
    
    size_t cursor = 14;
    size_t md_entry_block_size = 32;
    
    for (int i = 0; i < num_md_entries; ++i) {
        json current_entry;
        const uint8_t* entry_data = message + cursor;
        
        int64_t px_mantissa = readLE<int64_t>(entry_data, 0);
        current_entry["MDEntryPx"] = px_mantissa / 1000000000.0;
        
        int32_t size_mantissa = readLE<int32_t>(entry_data, 8);
        if (size_mantissa != NULL_INT32) current_entry["MDEntrySize"] = size_mantissa;
        else current_entry["MDEntrySize"] = nullptr;
        
        current_entry["SecurityID"] = readLE<int32_t>(entry_data, 12);
        current_entry["RptSeq"] = readLE<uint32_t>(entry_data, 16);
        
        int32_t num_orders = readLE<int32_t>(entry_data, 20);
        if (num_orders != NULL_INT32) current_entry["NumberOfOrders"] = num_orders;
        else current_entry["NumberOfOrders"] = nullptr;
        
        current_entry["MDPriceLevel"] = entry_data[24];
        
        uint8_t action_val = entry_data[25];
        auto it = MDUpdateAction.find(action_val);
        current_entry["MDUpdateAction"] = (it != MDUpdateAction.end()) ? it->second : "Unknown (" + std::to_string(action_val) + ")";
        
        char type_char = static_cast<char>(entry_data[26]);
        auto it2 = MDEntryTypeBook.find(type_char);
        current_entry["MDEntryType"] = (it2 != MDEntryTypeBook.end()) ? it2->second : "Unknown (" + std::to_string((int)(unsigned char)type_char) + ")";
        
        int32_t tradeable_size = readLE<int32_t>(entry_data, 27);
        if (tradeable_size != NULL_INT32) current_entry["TradeableSize"] = tradeable_size;
        else current_entry["TradeableSize"] = nullptr;
        
        result["MDEntries"].push_back(current_entry);
        cursor += md_entry_block_size;
    }
    
    result["OrderIDEntries"] = json::array();
    result["OrderIDEntriesBlockLength"] = readLE<uint16_t>(message, cursor);
    uint8_t num_order_id_entries = message[cursor + 2];
    result["NoOrderIDEntries"] = num_order_id_entries;
    
    cursor += 3; // advances past block length (2) and num in group (1)
    
    size_t order_id_entry_block_size = 24;
    for (int i = 0; i < num_order_id_entries; ++i) {
        json current_entry;
        const uint8_t* entry_data = message + cursor;
        
        current_entry["OrderID"] = readLE<uint64_t>(entry_data, 0);
        
        uint64_t priority = readLE<uint64_t>(entry_data, 8);
        if (priority != NULL_UINT64) current_entry["MDOrderPriority"] = priority;
        else current_entry["MDOrderPriority"] = nullptr;
        
        int32_t display_qty = readLE<int32_t>(entry_data, 16);
        if (display_qty != NULL_INT32) current_entry["MDDisplayQty"] = display_qty;
        else current_entry["MDDisplayQty"] = nullptr;
        
        uint8_t ref_id_val = entry_data[20];
        if (ref_id_val != 255) current_entry["ReferenceID"] = (uint32_t)ref_id_val; // simplified null check for 1 byte
        else current_entry["ReferenceID"] = nullptr;
        
        uint8_t action_val = entry_data[21];
        auto it = OrderUpdateAction.find(action_val);
        current_entry["OrderUpdateAction"] = (it != OrderUpdateAction.end()) ? it->second : "Unknown (" + std::to_string(action_val) + ")";
        
        result["OrderIDEntries"].push_back(current_entry);
        cursor += order_id_entry_block_size;
    }
    
    return result;
}

json decode47(const uint8_t* message, size_t /*length*/) {
    json result;
    uint64_t ts = readLE<uint64_t>(message, 0);
    result["TransactTime"] = datetimeFromNano(ts).first;
    
    parseMatchEventIndicator(message[8], result);
    
    result["BlockLength"] = readLE<uint16_t>(message, 10);
    result["NoMDEntries"] = readLE<uint16_t>(message, 12);
    
    size_t cursor = 14;
    result["Entries"] = json::array();
    
    size_t block_size = 40;
    for (int i = 0; i < result["NoMDEntries"].get<int>(); ++i) {
        json current_entry;
        const uint8_t* entry_data = message + cursor;
        
        uint64_t order_id = readLE<uint64_t>(entry_data, 0);
        if (order_id != NULL_UINT64) current_entry["OrderID"] = order_id;
        else current_entry["OrderID"] = nullptr;
        
        uint64_t priority = readLE<uint64_t>(entry_data, 8);
        if (priority != NULL_UINT64) current_entry["MDOrderPriority"] = priority;
        else current_entry["MDOrderPriority"] = nullptr;
        
        int64_t px_mantissa = readLE<int64_t>(entry_data, 16);
        if (px_mantissa != NULL_INT64) current_entry["MDEntryPx"] = px_mantissa / 1000000000.0;
        else current_entry["MDEntryPx"] = nullptr;
        
        uint32_t qty = readLE<uint32_t>(entry_data, 24);
        if (qty != NULL_UINT32) current_entry["MDDisplayQty"] = qty;
        else current_entry["MDDisplayQty"] = nullptr;
        
        current_entry["SecurityID"] = readLE<int32_t>(entry_data, 28);
        
        uint8_t action_val = entry_data[32];
        auto it = MDUpdateAction.find(action_val);
        current_entry["MDUpdateAction"] = (it != MDUpdateAction.end()) ? it->second : "Unknown (" + std::to_string(action_val) + ")";
        
        char type_char = static_cast<char>(entry_data[33]);
        auto it2 = MDEntryTypeBook.find(type_char);
        current_entry["MDEntryType"] = (it2 != MDEntryTypeBook.end()) ? it2->second : "Unknown (" + std::to_string((int)(unsigned char)type_char) + ")";
        
        result["Entries"].push_back(current_entry);
        cursor += block_size;
    }
    return result;
}

json decode48(const uint8_t* message, size_t /*length*/) {
    json result;
    uint64_t ts = readLE<uint64_t>(message, 0);
    result["TransactTime"] = datetimeFromNano(ts).first;
    
    parseMatchEventIndicator(message[8], result);
    
    result["MDEntriesBlockLength"] = readLE<uint16_t>(message, 11);
    uint8_t num_md_entries = message[13];
    result["NoMDEntries"] = num_md_entries;
    
    result["MDEntries"] = json::array();
    size_t cursor = 14;
    size_t md_entry_block_size = 32;
    
    for (int i = 0; i < num_md_entries; ++i) {
        json current_entry;
        const uint8_t* entry_data = message + cursor;
        
        int64_t px_mantissa = readLE<int64_t>(entry_data, 0);
        current_entry["MDEntryPx"] = px_mantissa / 1000000000.0;
        
        int32_t size_mantissa = readLE<int32_t>(entry_data, 8);
        if (size_mantissa != NULL_INT32) current_entry["MDEntrySize"] = size_mantissa;
        else current_entry["MDEntrySize"] = nullptr;
        
        current_entry["SecurityID"] = readLE<int32_t>(entry_data, 12);
        current_entry["RptSeq"] = readLE<uint32_t>(entry_data, 16);
        
        int32_t num_orders = readLE<int32_t>(entry_data, 20);
        if (num_orders != NULL_INT32) current_entry["NumberOfOrders"] = num_orders;
        else current_entry["NumberOfOrders"] = nullptr;
        
        uint8_t agg_val = entry_data[24];
        auto it_agg = AggressorSide.find(agg_val);
        current_entry["AggressorSide"] = (it_agg != AggressorSide.end()) ? it_agg->second : "Unknown (" + std::to_string(agg_val) + ")";
        
        uint8_t action_val = entry_data[25];
        auto it_act = MDUpdateAction.find(action_val);
        current_entry["MDUpdateAction"] = (it_act != MDUpdateAction.end()) ? it_act->second : "Unknown (" + std::to_string(action_val) + ")";
        
        uint32_t trade_entry_id = readLE<uint32_t>(entry_data, 26);
        if (trade_entry_id != NULL_UINT32) current_entry["MDTradeEntryID"] = trade_entry_id;
        else current_entry["MDTradeEntryID"] = nullptr;
        
        current_entry["MDEntryType"] = "Trade";
        
        result["MDEntries"].push_back(current_entry);
        cursor += md_entry_block_size;
    }
    
    result["OrderIDEntries"] = json::array();
    result["OrderIDEntriesBlockLength"] = readLE<uint16_t>(message, cursor);
    uint8_t num_order_id_entries = message[cursor+2];
    result["NoOrderIDEntries"] = num_order_id_entries;
    
    cursor += 3;
    
    size_t order_id_entry_block_size = 16;
    for (int i = 0; i < num_order_id_entries; ++i) {
        json current_entry;
        const uint8_t* entry_data = message + cursor;
        
        current_entry["OrderID"] = readLE<uint64_t>(entry_data, 0);
        
        int32_t last_qty = readLE<int32_t>(entry_data, 8);
        if (last_qty != NULL_INT32) current_entry["LastQty"] = last_qty;
        else current_entry["LastQty"] = nullptr;
        
        result["OrderIDEntries"].push_back(current_entry);
        cursor += order_id_entry_block_size;
    }
    
    return result;
}

json decode49(const uint8_t* message, size_t /*length*/) {
    json result;
    uint64_t ts = readLE<uint64_t>(message, 0);
    result["TransactTime"] = datetimeFromNano(ts).first;
    
    parseMatchEventIndicator(message[8], result);
    
    result["BlockLength"] = readLE<uint16_t>(message, 11);
    uint8_t num_in_group = message[13];
    result["NumInGroup"] = num_in_group;
    
    size_t cursor = 14;
    result["Entries"] = json::array();
    size_t block_size = 32;
    
    for (int i = 0; i < num_in_group; ++i) {
        json current_entry;
        const uint8_t* entry_data = message + cursor;
        
        int64_t px_mantissa = readLE<int64_t>(entry_data, 0);
        if (px_mantissa != NULL_INT64) current_entry["MDEntryPx"] = px_mantissa / 1000000000.0;
        else current_entry["MDEntryPx"] = nullptr;
        
        int32_t size_mantissa = readLE<int32_t>(entry_data, 8);
        if (size_mantissa != NULL_INT32) current_entry["MDEntrySize"] = size_mantissa;
        else current_entry["MDEntrySize"] = nullptr;
        
        current_entry["SecurityID"] = readLE<int32_t>(entry_data, 12);
        current_entry["RptSeq"] = readLE<uint32_t>(entry_data, 16);
        
        uint16_t trade_ref_date = readLE<uint16_t>(entry_data, 20);
        if (trade_ref_date != 65535) {
            // compute date string: 1970-01-01 + trade_ref_date days
            auto tp = std::chrono::system_clock::from_time_t(0) + std::chrono::hours(24 * trade_ref_date);
            time_t tt = std::chrono::system_clock::to_time_t(tp);
            struct tm tm_buf;
            gmtime_r(&tt, &tm_buf);
            std::stringstream ss;
            ss << std::put_time(&tm_buf, "%Y-%m-%d");
            current_entry["TradeReferenceDate"] = ss.str();
        } else {
            current_entry["TradeReferenceDate"] = nullptr;
        }
        
        uint8_t bitfield = entry_data[22];
        json trade_details = json::array();
        int bit_indices[] = {0, 1, 2, 3, 7};
        for (int k : bit_indices) {
            auto it = SettlPriceType.find(k);
            if (it != SettlPriceType.end()) {
                bool is_set = (bitfield & (1 << k));
                trade_details.push_back(is_set ? it->second.first : it->second.second);
            } else {
                trade_details.push_back("Unknown");
            }
        }
        current_entry["TradeDetails"] = trade_details;
        
        uint8_t action_val = entry_data[23];
        auto it_act = MDUpdateAction.find(action_val);
        current_entry["MDUpdateAction"] = (it_act != MDUpdateAction.end()) ? it_act->second : "Unknown";
        
        char type_char = static_cast<char>(entry_data[24]);
        auto it_type = MDEntryType.find(type_char);
        current_entry["MDEntryType"] = (it_type != MDEntryType.end()) ? it_type->second : "Unknown";
        
        result["Entries"].push_back(current_entry);
        cursor += block_size;
    }
    
    return result;
}

json decode50(const uint8_t* message, size_t /*length*/) {
    json result;
    uint64_t ts = readLE<uint64_t>(message, 0);
    result["TransactTime"] = datetimeFromNano(ts).first;
    
    parseMatchEventIndicator(message[8], result);
    
    result["BlockLength"] = readLE<uint16_t>(message, 11);
    uint8_t num_in_group = message[13];
    result["NumInGroup"] = num_in_group;
    
    size_t cursor = 14;
    result["Entries"] = json::array();
    size_t block_size = 32;
    
    for (int i = 0; i < num_in_group; ++i) {
        json current_entry;
        const uint8_t* entry_data = message + cursor;
        
        int64_t high_lim = readLE<int64_t>(entry_data, 0);
        if (high_lim != NULL_INT64) current_entry["HighLimitPrice"] = high_lim / 1000000000.0;
        else current_entry["HighLimitPrice"] = nullptr;
        
        int64_t low_lim = readLE<int64_t>(entry_data, 8);
        if (low_lim != NULL_INT64) current_entry["LowLimitPrice"] = low_lim / 1000000000.0;
        else current_entry["LowLimitPrice"] = nullptr;
        
        int64_t max_price_var = readLE<int64_t>(entry_data, 16);
        if (max_price_var != NULL_INT64) current_entry["MaxPriceVariation"] = max_price_var / 1000000000.0;
        else current_entry["MaxPriceVariation"] = nullptr;
        
        current_entry["SecurityID"] = readLE<int32_t>(entry_data, 24);
        current_entry["RptSeq"] = readLE<uint32_t>(entry_data, 28);
        
        current_entry["MDUpdateAction"] = MDUpdateAction.at(0); // "New"
        current_entry["MDEntryType"] = MDEntryType.at('g'); // "ThresholdLimitsandPriceBandVariation"
        
        result["Entries"].push_back(current_entry);
        cursor += block_size;
    }
    
    return result;
}

json decode51(const uint8_t* message, size_t /*length*/) {
    json result;
    uint64_t ts = readLE<uint64_t>(message, 0);
    result["TransactTime"] = datetimeFromNano(ts).first;
    
    parseMatchEventIndicator(message[8], result);
    
    result["BlockLength"] = readLE<uint16_t>(message, 11);
    uint8_t num_in_group = message[13];
    result["NumInGroup"] = num_in_group;
    
    size_t cursor = 14;
    result["Entries"] = json::array();
    size_t block_size = 24;
    
    for (int i = 0; i < num_in_group; ++i) {
        json current_entry;
        const uint8_t* entry_data = message + cursor;
        
        int64_t px_mantissa = readLE<int64_t>(entry_data, 0);
        if (px_mantissa != NULL_INT64) current_entry["MDEntryPx"] = px_mantissa / 1000000000.0;
        else current_entry["MDEntryPx"] = nullptr;
        
        current_entry["SecurityID"] = readLE<int32_t>(entry_data, 8);
        current_entry["RptSeq"] = readLE<uint32_t>(entry_data, 12);
        
        uint8_t flag = entry_data[16];
        if (flag != 255) {
            auto it = OpenCloseSettlFlag.find(flag);
            current_entry["OpenCloseSettlFlag"] = (it != OpenCloseSettlFlag.end()) ? it->second : "Unknown";
        } else {
            current_entry["OpenCloseSettlFlag"] = nullptr;
        }
        
        uint8_t action_val = entry_data[17];
        auto it_act = MDUpdateAction.find(action_val);
        current_entry["MDUpdateAction"] = (it_act != MDUpdateAction.end()) ? it_act->second : "Unknown";
        
        char type_char = static_cast<char>(entry_data[18]);
        auto it_type = MDEntryType.find(type_char);
        current_entry["MDEntryType"] = (it_type != MDEntryType.end()) ? it_type->second : "Unknown";
        
        int32_t size_mantissa = readLE<int32_t>(entry_data, 19);
        if (size_mantissa != NULL_INT32) current_entry["MDEntrySize"] = size_mantissa;
        else current_entry["MDEntrySize"] = nullptr;
        
        result["Entries"].push_back(current_entry);
        cursor += block_size;
    }
    
    return result;
}
