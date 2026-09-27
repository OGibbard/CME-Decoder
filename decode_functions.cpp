#include "decode_functions.hpp"
#include "useful.hpp"

#include <cstdio>
#include <cstring>
#include <ctime>

const int32_t NULL_INT32 = 2147483647;
const int64_t NULL_INT64 = 9223372036854775807LL;
const uint64_t NULL_UINT64 = 18446744073709551615ULL;
const uint32_t NULL_UINT32 = 4294967295U;

void put_match_flag(std::string& packet, bool& first, uint8_t bitfield, int bit) {
    if (!(bitfield & (1 << bit))) return;
    auto it = match_event_indicator.find(bit);
    if (it != match_event_indicator.end()) {
        put_bool(packet, first, it->second.c_str(), true);
    }
}

void decode_label(std::string& packet, bool& first, const PacketHeader& header, const char* message_type) {
    put_uint(packet, first, "BlockLength", header.block_length);
    put_str(packet, first, "MessageType", message_type);
    put_uint(packet, first, "MsgSeqNum", header.msg_seq_num);
    put_uint(packet, first, "MsgSize", header.msg_size);
    put_int(packet, first, "Num", header.num);
    put_uint(packet, first, "SchemaID", header.schema_id);
    put_str(packet, first, "SendingTime", header.sending_time);
    put_uint(packet, first, "TemplateID", header.template_ID);
    put_int(packet, first, "TextLength", static_cast<int64_t>(header.length) * 2);
    put_uint(packet, first, "Version", header.version);
}

void decode30(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message) {
    uint64_t ts = readLE<uint64_t>(message, 0);
    std::string transact_time = datetimeFromNano(ts).first;

    char secGroup[7] = {0};
    std::memcpy(secGroup, message + 8, 6);
    char asset[7] = {0};
    std::memcpy(asset, message + 14, 6);

    put_str(packet, first, "Asset", asset);
    put_uint(packet, first, "BlockLength", header.block_length);
    put_uint(packet, first, "HaltReason", message[28]);
    put_uint(packet, first, "MatchEventIndicator", message[26]);
    put_str(packet, first, "MessageType", "SecurityStatus30");
    put_uint(packet, first, "MsgSeqNum", header.msg_seq_num);
    put_uint(packet, first, "MsgSize", header.msg_size);
    put_int(packet, first, "Num", header.num);
    put_uint(packet, first, "SchemaID", header.schema_id);
    put_str(packet, first, "SecurityGroup", secGroup);
    put_int(packet, first, "SecurityID", readLE<int32_t>(message, 20));
    put_uint(packet, first, "SecurityTradingEvent", message[29]);
    put_uint(packet, first, "SecurityTradingStatus", message[27]);
    put_str(packet, first, "SendingTime", header.sending_time);
    put_uint(packet, first, "TemplateID", header.template_ID);
    put_int(packet, first, "TextLength", static_cast<int64_t>(header.length) * 2);
    put_uint(packet, first, "TradeDate", readLE<uint16_t>(message, 24));
    put_str(packet, first, "TransactTime", transact_time);
    put_uint(packet, first, "Version", header.version);
}

void decode37(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message) {
    uint64_t ts = readLE<uint64_t>(message, 0);
    std::string transact_time = datetimeFromNano(ts).first;
    uint8_t bitfield = message[8];

    uint16_t md_entries_block_length = readLE<uint16_t>(message, 11);
    uint8_t num_md_entries = message[13];

    put_uint(packet, first, "BlockLength", header.block_length);
    put_match_flag(packet, first, bitfield, 7);
    put_match_flag(packet, first, bitfield, 4);
    put_match_flag(packet, first, bitfield, 2);
    put_match_flag(packet, first, bitfield, 3);
    put_match_flag(packet, first, bitfield, 0);
    put_match_flag(packet, first, bitfield, 1);

    put_key(packet, first, "MDEntries");
    packet.push_back('[');
    size_t cursor = 14;
    size_t md_entry_block_size = 16;
    bool entry_first = true;
    for (int i = 0; i < num_md_entries; ++i) {
        if (!entry_first) packet.push_back(',');
        entry_first = false;
        const uint8_t* entry_data = message + cursor;
        packet.push_back('{');
        bool f = true;

        int32_t size_mantissa = readLE<int32_t>(entry_data, 0);
        if (size_mantissa != NULL_INT32) put_int(packet, f, "MDEntrySize", size_mantissa);
        else put_null(packet, f, "MDEntrySize");

        put_str(packet, f, "MDEntryType", "Electronic Volume");

        uint8_t action_val = entry_data[12];
        auto it = MDUpdateAction.find(action_val);
        std::string md_update_action = (it != MDUpdateAction.end()) ? it->second : "Unknown (" + std::to_string(action_val) + ")";
        put_str(packet, f, "MDUpdateAction", md_update_action);
        put_uint(packet, f, "RptSeq", readLE<uint32_t>(entry_data, 8));
        put_int(packet, f, "SecurityID", readLE<int32_t>(entry_data, 4));
        packet.push_back('}');
        cursor += md_entry_block_size;
    }
    packet.push_back(']');

    put_uint(packet, first, "MDEntriesBlockLength", md_entries_block_length);
    put_str(packet, first, "MessageType", "MDIncrementalRefreshVolume37");
    put_uint(packet, first, "MsgSeqNum", header.msg_seq_num);
    put_uint(packet, first, "MsgSize", header.msg_size);
    put_uint(packet, first, "NoMDEntries", num_md_entries);
    put_int(packet, first, "Num", header.num);
    put_match_flag(packet, first, bitfield, 5);
    put_match_flag(packet, first, bitfield, 6);
    put_uint(packet, first, "SchemaID", header.schema_id);
    put_str(packet, first, "SendingTime", header.sending_time);
    put_uint(packet, first, "TemplateID", header.template_ID);
    put_int(packet, first, "TextLength", static_cast<int64_t>(header.length) * 2);
    put_str(packet, first, "TransactTime", transact_time);
    put_uint(packet, first, "Version", header.version);
}

void decode46(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message, BookMsg& book) {
    uint64_t ts = readLE<uint64_t>(message, 0);
    std::string transact_time = datetimeFromNano(ts).first;
    book.transact_time = transact_time;
    uint8_t bitfield = message[8];

    uint16_t md_entries_block_length = readLE<uint16_t>(message, 11);
    uint8_t num_md_entries = message[13];

    put_uint(packet, first, "BlockLength", header.block_length);
    put_match_flag(packet, first, bitfield, 7);
    put_match_flag(packet, first, bitfield, 4);
    put_match_flag(packet, first, bitfield, 2);
    put_match_flag(packet, first, bitfield, 3);
    put_match_flag(packet, first, bitfield, 0);
    put_match_flag(packet, first, bitfield, 1);

    put_key(packet, first, "MDEntries");
    packet.push_back('[');
    size_t cursor = 14;
    size_t md_entry_block_size = 32;
    bool entry_first = true;
    for (int i = 0; i < num_md_entries; ++i) {
        if (!entry_first) packet.push_back(',');
        entry_first = false;
        const uint8_t* entry_data = message + cursor;
        packet.push_back('{');
        bool f = true;

        int64_t px_mantissa = readLE<int64_t>(entry_data, 0);
        put_double(packet, f, "MDEntryPx", px_mantissa / 1000000000.0);

        int32_t size_mantissa = readLE<int32_t>(entry_data, 8);
        if (size_mantissa != NULL_INT32) put_int(packet, f, "MDEntrySize", size_mantissa);
        else put_null(packet, f, "MDEntrySize");

        char type_char = static_cast<char>(entry_data[26]);
        auto it2 = MDEntryTypeBook.find(type_char);
        std::string md_entry_type = (it2 != MDEntryTypeBook.end()) ? it2->second : "Unknown (" + std::to_string((int)(unsigned char)type_char) + ")";
        put_str(packet, f, "MDEntryType", md_entry_type);

        uint8_t price_level = entry_data[24];
        put_uint(packet, f, "MDPriceLevel", price_level);

        uint8_t action_val = entry_data[25];
        auto it = MDUpdateAction.find(action_val);
        std::string md_update_action = (it != MDUpdateAction.end()) ? it->second : "Unknown (" + std::to_string(action_val) + ")";
        put_str(packet, f, "MDUpdateAction", md_update_action);

        int32_t num_orders = readLE<int32_t>(entry_data, 20);
        if (num_orders != NULL_INT32) put_int(packet, f, "NumberOfOrders", num_orders);
        else put_null(packet, f, "NumberOfOrders");

        put_uint(packet, f, "RptSeq", readLE<uint32_t>(entry_data, 16));
        int32_t security_id = readLE<int32_t>(entry_data, 12);
        put_int(packet, f, "SecurityID", security_id);

        int32_t tradeable_size = readLE<int32_t>(entry_data, 27);
        if (tradeable_size != NULL_INT32) put_int(packet, f, "TradeableSize", tradeable_size);
        else put_null(packet, f, "TradeableSize");
        packet.push_back('}');

        BookLevel level;
        level.security_id = security_id;
        level.entry_type = md_entry_type;
        level.action = md_update_action;
        level.has_price_level = true;
        level.price_level = price_level;
        level.level.price = px_mantissa / 1000000000.0;
        if (size_mantissa != NULL_INT32) level.level.size = size_mantissa;
        if (num_orders != NULL_INT32) level.level.number_of_orders = num_orders;
        if (tradeable_size != NULL_INT32) level.level.tradeable_size = tradeable_size;
        book.entries.push_back(level);

        cursor += md_entry_block_size;
    }
    packet.push_back(']');

    put_uint(packet, first, "MDEntriesBlockLength", md_entries_block_length);
    put_str(packet, first, "MessageType", "MDIncrementalRefreshBook46");
    put_uint(packet, first, "MsgSeqNum", header.msg_seq_num);
    put_uint(packet, first, "MsgSize", header.msg_size);
    put_uint(packet, first, "NoMDEntries", num_md_entries);

    uint16_t order_id_entries_block_length = readLE<uint16_t>(message, cursor);
    uint8_t num_order_id_entries = message[cursor + 2];
    cursor += 3; // advances past block length (2) and num in group (1)

    put_uint(packet, first, "NoOrderIDEntries", num_order_id_entries);
    put_int(packet, first, "Num", header.num);

    put_key(packet, first, "OrderIDEntries");
    packet.push_back('[');
    size_t order_id_entry_block_size = 24;
    entry_first = true;
    for (int i = 0; i < num_order_id_entries; ++i) {
        if (!entry_first) packet.push_back(',');
        entry_first = false;
        const uint8_t* entry_data = message + cursor;
        packet.push_back('{');
        bool f = true;

        int32_t display_qty = readLE<int32_t>(entry_data, 16);
        if (display_qty != NULL_INT32) put_int(packet, f, "MDDisplayQty", display_qty);
        else put_null(packet, f, "MDDisplayQty");

        uint64_t priority = readLE<uint64_t>(entry_data, 8);
        if (priority != NULL_UINT64) put_uint(packet, f, "MDOrderPriority", priority);
        else put_null(packet, f, "MDOrderPriority");

        put_uint(packet, f, "OrderID", readLE<uint64_t>(entry_data, 0));

        uint8_t action_val = entry_data[21];
        auto it = OrderUpdateAction.find(action_val);
        std::string order_update_action = (it != OrderUpdateAction.end()) ? it->second : "Unknown (" + std::to_string(action_val) + ")";
        put_str(packet, f, "OrderUpdateAction", order_update_action);

        uint8_t ref_id_val = entry_data[20];
        if (ref_id_val != 255) put_uint(packet, f, "ReferenceID", ref_id_val);
        else put_null(packet, f, "ReferenceID");

        packet.push_back('}');
        cursor += order_id_entry_block_size;
    }
    packet.push_back(']');

    put_uint(packet, first, "OrderIDEntriesBlockLength", order_id_entries_block_length);
    put_match_flag(packet, first, bitfield, 5);
    put_match_flag(packet, first, bitfield, 6);
    put_uint(packet, first, "SchemaID", header.schema_id);
    put_str(packet, first, "SendingTime", header.sending_time);
    put_uint(packet, first, "TemplateID", header.template_ID);
    put_int(packet, first, "TextLength", static_cast<int64_t>(header.length) * 2);
    put_str(packet, first, "TransactTime", transact_time);
    put_uint(packet, first, "Version", header.version);
}

void decode47(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message) {
    uint64_t ts = readLE<uint64_t>(message, 0);
    std::string transact_time = datetimeFromNano(ts).first;
    uint8_t bitfield = message[8];

    // groupSize starts after the 11-byte root: blockLength uint16, numInGroup uint8
    uint16_t block_length = readLE<uint16_t>(message, 11);
    uint8_t num_md_entries = message[13];

    put_uint(packet, first, "BlockLength", block_length);
    put_match_flag(packet, first, bitfield, 7);

    put_key(packet, first, "Entries");
    packet.push_back('[');
    size_t cursor = 14;
    size_t block_size = 40;
    bool entry_first = true;
    for (int i = 0; i < num_md_entries; ++i) {
        if (!entry_first) packet.push_back(',');
        entry_first = false;
        const uint8_t* entry_data = message + cursor;
        packet.push_back('{');
        bool f = true;

        uint32_t qty = readLE<uint32_t>(entry_data, 24);
        if (qty != NULL_UINT32) put_uint(packet, f, "MDDisplayQty", qty);
        else put_null(packet, f, "MDDisplayQty");

        int64_t px_mantissa = readLE<int64_t>(entry_data, 16);
        if (px_mantissa != NULL_INT64) put_double(packet, f, "MDEntryPx", px_mantissa / 1000000000.0);
        else put_null(packet, f, "MDEntryPx");

        char type_char = static_cast<char>(entry_data[33]);
        auto it2 = MDEntryTypeBook.find(type_char);
        std::string md_entry_type = (it2 != MDEntryTypeBook.end()) ? it2->second : "Unknown (" + std::to_string((int)(unsigned char)type_char) + ")";
        put_str(packet, f, "MDEntryType", md_entry_type);

        uint64_t priority = readLE<uint64_t>(entry_data, 8);
        if (priority != NULL_UINT64) put_uint(packet, f, "MDOrderPriority", priority);
        else put_null(packet, f, "MDOrderPriority");

        uint8_t action_val = entry_data[32];
        auto it = MDUpdateAction.find(action_val);
        std::string md_update_action = (it != MDUpdateAction.end()) ? it->second : "Unknown (" + std::to_string(action_val) + ")";
        put_str(packet, f, "MDUpdateAction", md_update_action);

        uint64_t order_id = readLE<uint64_t>(entry_data, 0);
        if (order_id != NULL_UINT64) put_uint(packet, f, "OrderID", order_id);
        else put_null(packet, f, "OrderID");

        put_int(packet, f, "SecurityID", readLE<int32_t>(entry_data, 28));
        packet.push_back('}');
        cursor += block_size;
    }
    packet.push_back(']');

    put_match_flag(packet, first, bitfield, 4);
    put_match_flag(packet, first, bitfield, 2);
    put_match_flag(packet, first, bitfield, 3);
    put_match_flag(packet, first, bitfield, 0);
    put_match_flag(packet, first, bitfield, 1);
    put_str(packet, first, "MessageType", "MDIncrementalRefreshOrderBook47");
    put_uint(packet, first, "MsgSeqNum", header.msg_seq_num);
    put_uint(packet, first, "MsgSize", header.msg_size);
    put_uint(packet, first, "NoMDEntries", num_md_entries);
    put_int(packet, first, "Num", header.num);
    put_match_flag(packet, first, bitfield, 5);
    put_match_flag(packet, first, bitfield, 6);
    put_uint(packet, first, "SchemaID", header.schema_id);
    put_str(packet, first, "SendingTime", header.sending_time);
    put_uint(packet, first, "TemplateID", header.template_ID);
    put_int(packet, first, "TextLength", static_cast<int64_t>(header.length) * 2);
    put_str(packet, first, "TransactTime", transact_time);
    put_uint(packet, first, "Version", header.version);
}

void decode48(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message) {
    uint64_t ts = readLE<uint64_t>(message, 0);
    std::string transact_time = datetimeFromNano(ts).first;
    uint8_t bitfield = message[8];

    uint16_t md_entries_block_length = readLE<uint16_t>(message, 11);
    uint8_t num_md_entries = message[13];

    put_uint(packet, first, "BlockLength", header.block_length);
    put_match_flag(packet, first, bitfield, 7);
    put_match_flag(packet, first, bitfield, 4);
    put_match_flag(packet, first, bitfield, 2);
    put_match_flag(packet, first, bitfield, 3);
    put_match_flag(packet, first, bitfield, 0);
    put_match_flag(packet, first, bitfield, 1);

    put_key(packet, first, "MDEntries");
    packet.push_back('[');
    size_t cursor = 14;
    size_t md_entry_block_size = 32;
    bool entry_first = true;
    for (int i = 0; i < num_md_entries; ++i) {
        if (!entry_first) packet.push_back(',');
        entry_first = false;
        const uint8_t* entry_data = message + cursor;
        packet.push_back('{');
        bool f = true;

        uint8_t agg_val = entry_data[24];
        auto it_agg = AggressorSide.find(agg_val);
        std::string aggressor_side = (it_agg != AggressorSide.end()) ? it_agg->second : "Unknown (" + std::to_string(agg_val) + ")";
        put_str(packet, f, "AggressorSide", aggressor_side);

        int64_t px_mantissa = readLE<int64_t>(entry_data, 0);
        put_double(packet, f, "MDEntryPx", px_mantissa / 1000000000.0);

        int32_t size_mantissa = readLE<int32_t>(entry_data, 8);
        if (size_mantissa != NULL_INT32) put_int(packet, f, "MDEntrySize", size_mantissa);
        else put_null(packet, f, "MDEntrySize");

        put_str(packet, f, "MDEntryType", "Trade");

        uint32_t trade_entry_id = readLE<uint32_t>(entry_data, 26);
        if (trade_entry_id != NULL_UINT32) put_uint(packet, f, "MDTradeEntryID", trade_entry_id);
        else put_null(packet, f, "MDTradeEntryID");

        uint8_t action_val = entry_data[25];
        auto it_act = MDUpdateAction.find(action_val);
        std::string md_update_action = (it_act != MDUpdateAction.end()) ? it_act->second : "Unknown (" + std::to_string(action_val) + ")";
        put_str(packet, f, "MDUpdateAction", md_update_action);

        int32_t num_orders = readLE<int32_t>(entry_data, 20);
        if (num_orders != NULL_INT32) put_int(packet, f, "NumberOfOrders", num_orders);
        else put_null(packet, f, "NumberOfOrders");

        put_uint(packet, f, "RptSeq", readLE<uint32_t>(entry_data, 16));
        put_int(packet, f, "SecurityID", readLE<int32_t>(entry_data, 12));
        packet.push_back('}');
        cursor += md_entry_block_size;
    }
    packet.push_back(']');

    put_uint(packet, first, "MDEntriesBlockLength", md_entries_block_length);
    put_str(packet, first, "MessageType", "MDIncrementalRefreshTradeSummary48");
    put_uint(packet, first, "MsgSeqNum", header.msg_seq_num);
    put_uint(packet, first, "MsgSize", header.msg_size);
    put_uint(packet, first, "NoMDEntries", num_md_entries);

    uint16_t order_id_entries_block_length = readLE<uint16_t>(message, cursor);
    uint8_t num_order_id_entries = message[cursor + 2];
    cursor += 3;

    put_uint(packet, first, "NoOrderIDEntries", num_order_id_entries);
    put_int(packet, first, "Num", header.num);

    put_key(packet, first, "OrderIDEntries");
    packet.push_back('[');
    size_t order_id_entry_block_size = 16;
    entry_first = true;
    for (int i = 0; i < num_order_id_entries; ++i) {
        if (!entry_first) packet.push_back(',');
        entry_first = false;
        const uint8_t* entry_data = message + cursor;
        packet.push_back('{');
        bool f = true;

        int32_t last_qty = readLE<int32_t>(entry_data, 8);
        if (last_qty != NULL_INT32) put_int(packet, f, "LastQty", last_qty);
        else put_null(packet, f, "LastQty");
        put_uint(packet, f, "OrderID", readLE<uint64_t>(entry_data, 0));
        packet.push_back('}');
        cursor += order_id_entry_block_size;
    }
    packet.push_back(']');

    put_uint(packet, first, "OrderIDEntriesBlockLength", order_id_entries_block_length);
    put_match_flag(packet, first, bitfield, 5);
    put_match_flag(packet, first, bitfield, 6);
    put_uint(packet, first, "SchemaID", header.schema_id);
    put_str(packet, first, "SendingTime", header.sending_time);
    put_uint(packet, first, "TemplateID", header.template_ID);
    put_int(packet, first, "TextLength", static_cast<int64_t>(header.length) * 2);
    put_str(packet, first, "TransactTime", transact_time);
    put_uint(packet, first, "Version", header.version);
}

void decode49(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message) {
    uint64_t ts = readLE<uint64_t>(message, 0);
    std::string transact_time = datetimeFromNano(ts).first;
    uint8_t bitfield = message[8];

    uint16_t block_length = readLE<uint16_t>(message, 11);
    uint8_t num_in_group = message[13];

    put_uint(packet, first, "BlockLength", block_length);
    put_match_flag(packet, first, bitfield, 7);

    put_key(packet, first, "Entries");
    packet.push_back('[');
    size_t cursor = 14;
    size_t block_size = 32;
    bool entry_first = true;
    for (int i = 0; i < num_in_group; ++i) {
        if (!entry_first) packet.push_back(',');
        entry_first = false;
        const uint8_t* entry_data = message + cursor;
        packet.push_back('{');
        bool f = true;

        int64_t px_mantissa = readLE<int64_t>(entry_data, 0);
        if (px_mantissa != NULL_INT64) put_double(packet, f, "MDEntryPx", px_mantissa / 1000000000.0);
        else put_null(packet, f, "MDEntryPx");

        int32_t size_mantissa = readLE<int32_t>(entry_data, 8);
        if (size_mantissa != NULL_INT32) put_int(packet, f, "MDEntrySize", size_mantissa);
        else put_null(packet, f, "MDEntrySize");

        char type_char = static_cast<char>(entry_data[24]);
        auto it_type = MDEntryType.find(type_char);
        std::string md_entry_type = (it_type != MDEntryType.end()) ? it_type->second : "Unknown";
        put_str(packet, f, "MDEntryType", md_entry_type);

        uint8_t action_val = entry_data[23];
        auto it_act = MDUpdateAction.find(action_val);
        std::string md_update_action = (it_act != MDUpdateAction.end()) ? it_act->second : "Unknown";
        put_str(packet, f, "MDUpdateAction", md_update_action);

        put_uint(packet, f, "RptSeq", readLE<uint32_t>(entry_data, 16));
        put_int(packet, f, "SecurityID", readLE<int32_t>(entry_data, 12));

        put_key(packet, f, "TradeDetails");
        packet.push_back('[');
        bool detail_first = true;
        int bit_indices[] = {0, 1, 2, 3, 7};
        uint8_t settl_bits = entry_data[22];
        for (int bit : bit_indices) {
            auto it = SettlPriceType.find(bit);
            std::string detail = "Unknown";
            if (it != SettlPriceType.end()) {
                bool is_set = settl_bits & (1 << bit);
                detail = is_set ? it->second.first : it->second.second;
            }
            if (!detail_first) packet.push_back(',');
            detail_first = false;
            appendJsonString(packet, detail.data(), detail.size());
        }
        packet.push_back(']');

        uint16_t trade_ref_date = readLE<uint16_t>(entry_data, 20);
        if (trade_ref_date != 65535) {
            time_t tt = static_cast<time_t>(trade_ref_date) * 86400;
            struct tm tm_buf;
            gmtime_r(&tt, &tm_buf);
            char date_buf[16];
            std::snprintf(date_buf, sizeof(date_buf), "%04d-%02d-%02d", tm_buf.tm_year + 1900, tm_buf.tm_mon + 1, tm_buf.tm_mday);
            put_str(packet, f, "TradeReferenceDate", date_buf);
        } else {
            put_null(packet, f, "TradeReferenceDate");
        }

        packet.push_back('}');
        cursor += block_size;
    }
    packet.push_back(']');

    put_match_flag(packet, first, bitfield, 4);
    put_match_flag(packet, first, bitfield, 2);
    put_match_flag(packet, first, bitfield, 3);
    put_match_flag(packet, first, bitfield, 0);
    put_match_flag(packet, first, bitfield, 1);
    put_str(packet, first, "MessageType", "MDIncrementalRefreshDailyStatistics49");
    put_uint(packet, first, "MsgSeqNum", header.msg_seq_num);
    put_uint(packet, first, "MsgSize", header.msg_size);
    put_int(packet, first, "Num", header.num);
    put_uint(packet, first, "NumInGroup", num_in_group);
    put_match_flag(packet, first, bitfield, 5);
    put_match_flag(packet, first, bitfield, 6);
    put_uint(packet, first, "SchemaID", header.schema_id);
    put_str(packet, first, "SendingTime", header.sending_time);
    put_uint(packet, first, "TemplateID", header.template_ID);
    put_int(packet, first, "TextLength", static_cast<int64_t>(header.length) * 2);
    put_str(packet, first, "TransactTime", transact_time);
    put_uint(packet, first, "Version", header.version);
}

void decode50(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message) {
    uint64_t ts = readLE<uint64_t>(message, 0);
    std::string transact_time = datetimeFromNano(ts).first;
    uint8_t bitfield = message[8];

    uint16_t block_length = readLE<uint16_t>(message, 11);
    uint8_t num_in_group = message[13];

    put_uint(packet, first, "BlockLength", block_length);
    put_match_flag(packet, first, bitfield, 7);

    put_key(packet, first, "Entries");
    packet.push_back('[');
    size_t cursor = 14;
    size_t block_size = 32;
    bool entry_first = true;
    for (int i = 0; i < num_in_group; ++i) {
        if (!entry_first) packet.push_back(',');
        entry_first = false;
        const uint8_t* entry_data = message + cursor;
        packet.push_back('{');
        bool f = true;

        int64_t high_lim = readLE<int64_t>(entry_data, 0);
        if (high_lim != NULL_INT64) put_double(packet, f, "HighLimitPrice", high_lim / 1000000000.0);
        else put_null(packet, f, "HighLimitPrice");

        int64_t low_lim = readLE<int64_t>(entry_data, 8);
        if (low_lim != NULL_INT64) put_double(packet, f, "LowLimitPrice", low_lim / 1000000000.0);
        else put_null(packet, f, "LowLimitPrice");

        put_str(packet, f, "MDEntryType", MDEntryType.at('g'));
        put_str(packet, f, "MDUpdateAction", MDUpdateAction.at(0));

        int64_t max_price_var = readLE<int64_t>(entry_data, 16);
        if (max_price_var != NULL_INT64) put_double(packet, f, "MaxPriceVariation", max_price_var / 1000000000.0);
        else put_null(packet, f, "MaxPriceVariation");

        put_uint(packet, f, "RptSeq", readLE<uint32_t>(entry_data, 28));
        put_int(packet, f, "SecurityID", readLE<int32_t>(entry_data, 24));
        packet.push_back('}');
        cursor += block_size;
    }
    packet.push_back(']');

    put_match_flag(packet, first, bitfield, 4);
    put_match_flag(packet, first, bitfield, 2);
    put_match_flag(packet, first, bitfield, 3);
    put_match_flag(packet, first, bitfield, 0);
    put_match_flag(packet, first, bitfield, 1);
    put_str(packet, first, "MessageType", "MDIncrementalRefreshLimitsBanding50");
    put_uint(packet, first, "MsgSeqNum", header.msg_seq_num);
    put_uint(packet, first, "MsgSize", header.msg_size);
    put_int(packet, first, "Num", header.num);
    put_uint(packet, first, "NumInGroup", num_in_group);
    put_match_flag(packet, first, bitfield, 5);
    put_match_flag(packet, first, bitfield, 6);
    put_uint(packet, first, "SchemaID", header.schema_id);
    put_str(packet, first, "SendingTime", header.sending_time);
    put_uint(packet, first, "TemplateID", header.template_ID);
    put_int(packet, first, "TextLength", static_cast<int64_t>(header.length) * 2);
    put_str(packet, first, "TransactTime", transact_time);
    put_uint(packet, first, "Version", header.version);
}

void decode51(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message) {
    uint64_t ts = readLE<uint64_t>(message, 0);
    std::string transact_time = datetimeFromNano(ts).first;
    uint8_t bitfield = message[8];

    uint16_t block_length = readLE<uint16_t>(message, 11);
    uint8_t num_in_group = message[13];

    put_uint(packet, first, "BlockLength", block_length);
    put_match_flag(packet, first, bitfield, 7);

    put_key(packet, first, "Entries");
    packet.push_back('[');
    size_t cursor = 14;
    size_t block_size = 24;
    bool entry_first = true;
    for (int i = 0; i < num_in_group; ++i) {
        if (!entry_first) packet.push_back(',');
        entry_first = false;
        const uint8_t* entry_data = message + cursor;
        packet.push_back('{');
        bool f = true;

        int64_t px_mantissa = readLE<int64_t>(entry_data, 0);
        if (px_mantissa != NULL_INT64) put_double(packet, f, "MDEntryPx", px_mantissa / 1000000000.0);
        else put_null(packet, f, "MDEntryPx");

        int32_t size_mantissa = readLE<int32_t>(entry_data, 19);
        if (size_mantissa != NULL_INT32) put_int(packet, f, "MDEntrySize", size_mantissa);
        else put_null(packet, f, "MDEntrySize");

        char type_char = static_cast<char>(entry_data[18]);
        auto it_type = MDEntryType.find(type_char);
        std::string md_entry_type = (it_type != MDEntryType.end()) ? it_type->second : "Unknown";
        put_str(packet, f, "MDEntryType", md_entry_type);

        uint8_t action_val = entry_data[17];
        auto it_act = MDUpdateAction.find(action_val);
        std::string md_update_action = (it_act != MDUpdateAction.end()) ? it_act->second : "Unknown";
        put_str(packet, f, "MDUpdateAction", md_update_action);

        uint8_t flag = entry_data[16];
        if (flag != 255) {
            auto it = OpenCloseSettlFlag.find(flag);
            std::string open_close = (it != OpenCloseSettlFlag.end()) ? it->second : "Unknown";
            put_str(packet, f, "OpenCloseSettlFlag", open_close);
        } else {
            put_null(packet, f, "OpenCloseSettlFlag");
        }

        put_uint(packet, f, "RptSeq", readLE<uint32_t>(entry_data, 12));
        put_int(packet, f, "SecurityID", readLE<int32_t>(entry_data, 8));
        packet.push_back('}');
        cursor += block_size;
    }
    packet.push_back(']');

    put_match_flag(packet, first, bitfield, 4);
    put_match_flag(packet, first, bitfield, 2);
    put_match_flag(packet, first, bitfield, 3);
    put_match_flag(packet, first, bitfield, 0);
    put_match_flag(packet, first, bitfield, 1);
    put_str(packet, first, "MessageType", "MDIncrementalRefreshSessionStatistics51");
    put_uint(packet, first, "MsgSeqNum", header.msg_seq_num);
    put_uint(packet, first, "MsgSize", header.msg_size);
    put_int(packet, first, "Num", header.num);
    put_uint(packet, first, "NumInGroup", num_in_group);
    put_match_flag(packet, first, bitfield, 5);
    put_match_flag(packet, first, bitfield, 6);
    put_uint(packet, first, "SchemaID", header.schema_id);
    put_str(packet, first, "SendingTime", header.sending_time);
    put_uint(packet, first, "TemplateID", header.template_ID);
    put_int(packet, first, "TextLength", static_cast<int64_t>(header.length) * 2);
    put_str(packet, first, "TransactTime", transact_time);
    put_uint(packet, first, "Version", header.version);
}

void decode52(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message, BookMsg& book) {
    book.last_msg_seq_num_processed = readLE<uint32_t>(message, 0);
    book.has_last_msg_seq = true;
    book.security_id = readLE<int32_t>(message, 8);
    uint32_t tot_num_reports = readLE<uint32_t>(message, 4);
    uint32_t rpt_seq = readLE<uint32_t>(message, 12);
    std::string transact_time = datetimeFromNano(readLE<uint64_t>(message, 16)).first;
    std::string last_update_time = datetimeFromNano(readLE<uint64_t>(message, 24)).first;
    book.transact_time = transact_time;
    uint16_t trade_date = readLE<uint16_t>(message, 32);
    uint8_t md_security_trading_status = message[34];

    int64_t high_lim = readLE<int64_t>(message, 35);
    int64_t low_lim = readLE<int64_t>(message, 43);
    int64_t max_price_var = readLE<int64_t>(message, 51);
    uint16_t md_entries_block_length = readLE<uint16_t>(message, 59);
    uint8_t num_md_entries = message[61];

    put_uint(packet, first, "BlockLength", header.block_length);
    if (high_lim != NULL_INT64) put_double(packet, first, "HighLimitPrice", high_lim / 1000000000.0);
    else put_null(packet, first, "HighLimitPrice");
    put_uint(packet, first, "LastMsgSeqNumProcessed", book.last_msg_seq_num_processed);
    put_str(packet, first, "LastUpdateTime", last_update_time);
    if (low_lim != NULL_INT64) put_double(packet, first, "LowLimitPrice", low_lim / 1000000000.0);
    else put_null(packet, first, "LowLimitPrice");

    put_key(packet, first, "MDEntries");
    packet.push_back('[');
    size_t cursor = 62;
    size_t block_size = 22;
    bool entry_first = true;
    for (int i = 0; i < num_md_entries; ++i) {
        if (!entry_first) packet.push_back(',');
        entry_first = false;
        const uint8_t* entry_data = message + cursor;
        packet.push_back('{');
        bool f = true;

        int64_t px_mantissa = readLE<int64_t>(entry_data, 0);
        if (px_mantissa != NULL_INT64) put_double(packet, f, "MDEntryPx", px_mantissa / 1000000000.0);
        else put_null(packet, f, "MDEntryPx");

        int32_t size_mantissa = readLE<int32_t>(entry_data, 8);
        if (size_mantissa != NULL_INT32) put_int(packet, f, "MDEntrySize", size_mantissa);
        else put_null(packet, f, "MDEntrySize");

        char type_char = static_cast<char>(entry_data[21]);
        auto it_type = MDEntryType.find(type_char);
        std::string md_entry_type = (it_type != MDEntryType.end()) ? it_type->second : "Unknown";
        put_str(packet, f, "MDEntryType", md_entry_type);

        uint8_t price_level = entry_data[16];
        if (price_level != 127) put_uint(packet, f, "MDPriceLevel", price_level);
        else put_null(packet, f, "MDPriceLevel");

        int32_t num_orders = readLE<int32_t>(entry_data, 12);
        if (num_orders != NULL_INT32) put_int(packet, f, "NumberOfOrders", num_orders);
        else put_null(packet, f, "NumberOfOrders");
        packet.push_back('}');

        BookLevel level;
        level.security_id = book.security_id;
        level.entry_type = md_entry_type;
        level.has_price_level = price_level != 127;
        level.price_level = price_level;
        if (px_mantissa != NULL_INT64) level.level.price = px_mantissa / 1000000000.0;
        if (size_mantissa != NULL_INT32) level.level.size = size_mantissa;
        if (num_orders != NULL_INT32) level.level.number_of_orders = num_orders;
        book.entries.push_back(level);

        cursor += block_size;
    }
    packet.push_back(']');

    put_uint(packet, first, "MDEntriesBlockLength", md_entries_block_length);
    put_uint(packet, first, "MDSecurityTradingStatus", md_security_trading_status);
    if (max_price_var != NULL_INT64) put_double(packet, first, "MaxPriceVariation", max_price_var / 1000000000.0);
    else put_null(packet, first, "MaxPriceVariation");
    put_str(packet, first, "MessageType", "SnapshotFullRefresh52");
    put_uint(packet, first, "MsgSeqNum", header.msg_seq_num);
    put_uint(packet, first, "MsgSize", header.msg_size);
    put_uint(packet, first, "NoMDEntries", num_md_entries);
    put_int(packet, first, "Num", header.num);
    put_uint(packet, first, "RptSeq", rpt_seq);
    put_uint(packet, first, "SchemaID", header.schema_id);
    put_int(packet, first, "SecurityID", book.security_id);
    put_str(packet, first, "SendingTime", header.sending_time);
    put_uint(packet, first, "TemplateID", header.template_ID);
    put_int(packet, first, "TextLength", static_cast<int64_t>(header.length) * 2);
    put_uint(packet, first, "TotNumReports", tot_num_reports);
    put_uint(packet, first, "TradeDate", trade_date);
    put_str(packet, first, "TransactTime", transact_time);
    put_uint(packet, first, "Version", header.version);
}
