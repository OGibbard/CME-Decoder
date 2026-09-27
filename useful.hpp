#ifndef USEFUL_HPP
#define USEFUL_HPP

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <string>
#include <utility>
#include <vector>

template <typename T>
inline T readLE(const uint8_t* buf, size_t offset) {
    T val;
    std::memcpy(&val, buf + offset, sizeof(T));
    return val;
}

inline std::pair<std::string, std::string> datetimeFromNano(uint64_t nano_timestamp) {
    const time_t sec = static_cast<time_t>(nano_timestamp / 1000000000ULL);
    const unsigned us = static_cast<unsigned>((nano_timestamp / 1000ULL) % 1000000ULL);

    static time_t cached_sec = 0;
    static bool have_cache = false;
    static tm cached_tm{};
    if (!have_cache || sec != cached_sec) {
        localtime_r(&sec, &cached_tm);
        cached_sec = sec;
        have_cache = true;
    }

    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d.%06u",
                  cached_tm.tm_year + 1900, cached_tm.tm_mon + 1, cached_tm.tm_mday,
                  cached_tm.tm_hour, cached_tm.tm_min, cached_tm.tm_sec, us);
    std::string my_time_str(buf);
    return {my_time_str, my_time_str};
}

void appendF64(std::string& buf, double value);

inline void appendU64(std::string& buf, uint64_t x) {
    char tmp[20];
    char* p = tmp + 20;
    do {
        *--p = static_cast<char>('0' + x % 10);
        x /= 10;
    } while (x);
    buf.append(p, static_cast<size_t>((tmp + 20) - p));
}

inline void appendI64(std::string& buf, int64_t v) {
    if (v < 0) {
        buf.push_back('-');
        appendU64(buf, static_cast<uint64_t>(-(v + 1)) + 1);
    } else {
        appendU64(buf, static_cast<uint64_t>(v));
    }
}

inline void appendJsonString(std::string& buf, const char* s, size_t n) {
    buf.push_back('"');
    for (size_t i = 0; i < n; ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        switch (c) {
            case '"': buf.append("\\\""); break;
            case '\\': buf.append("\\\\"); break;
            case '\b': buf.append("\\b"); break;
            case '\f': buf.append("\\f"); break;
            case '\n': buf.append("\\n"); break;
            case '\r': buf.append("\\r"); break;
            case '\t': buf.append("\\t"); break;
            default:
                if (c < 0x20) {
                    char u[8];
                    std::snprintf(u, sizeof(u), "\\u%04x", c);
                    buf.append(u);
                } else {
                    buf.push_back(static_cast<char>(c));
                }
        }
    }
    buf.push_back('"');
}

// Fields are appended in sorted key order, which is what nlohmann::json produced.
inline void put_sep(std::string& out, bool& first) {
    if (!first) out.push_back(',');
    first = false;
}

inline void put_key(std::string& out, bool& first, const char* key) {
    put_sep(out, first);
    out.push_back('"');
    out.append(key);
    out.append("\":");
}

inline void put_int(std::string& out, bool& first, const char* key, int64_t value) {
    put_key(out, first, key);
    appendI64(out, value);
}

inline void put_uint(std::string& out, bool& first, const char* key, uint64_t value) {
    put_key(out, first, key);
    appendU64(out, value);
}

inline void put_double(std::string& out, bool& first, const char* key, double value) {
    put_key(out, first, key);
    appendF64(out, value);
}

inline void put_bool(std::string& out, bool& first, const char* key, bool value) {
    put_key(out, first, key);
    out.append(value ? "true" : "false");
}

inline void put_null(std::string& out, bool& first, const char* key) {
    put_key(out, first, key);
    out.append("null");
}

inline void put_str(std::string& out, bool& first, const char* key, const char* value) {
    put_key(out, first, key);
    appendJsonString(out, value, std::strlen(value));
}

inline void put_str(std::string& out, bool& first, const char* key, const std::string& value) {
    put_key(out, first, key);
    appendJsonString(out, value.data(), value.size());
}

extern const std::map<int, std::string> match_event_indicator;
extern const std::map<int, std::string> MDUpdateAction;
extern const std::map<char, std::string> MDEntryTypeBook;
extern const std::map<int, std::string> OrderUpdateAction;
extern const std::map<char, std::string> MDEntryType;
extern const std::map<int, std::pair<std::string, std::string>> SettlPriceType;
extern const std::map<int, std::string> OpenCloseSettlFlag;
extern const std::map<int, std::string> AggressorSide;

#endif // USEFUL_HPP
