#ifndef USEFUL_HPP
#define USEFUL_HPP

#include <cstdint>
#include <cstring>
#include <string>
#include <map>
#include <vector>
#include <iomanip>
#include <sstream>
#include <chrono>

template <typename T>
inline T readLE(const uint8_t* buf, size_t offset) {
    T val;
    std::memcpy(&val, buf + offset, sizeof(T));
    return val;
}

inline std::pair<std::string, std::string> datetimeFromNano(uint64_t nano_timestamp) {
    auto duration = std::chrono::nanoseconds(nano_timestamp);
    auto time_point = std::chrono::time_point<std::chrono::system_clock>(std::chrono::duration_cast<std::chrono::system_clock::duration>(duration));

    time_t tt = std::chrono::system_clock::to_time_t(time_point);
    struct tm tm_buf;
    localtime_r(&tt, &tm_buf); // MacOS allows this. Or use gmtime_r if UTC preferred

    std::stringstream ss;
    ss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S");
    
    // Add fractional seconds (microseconds for python parity here)
    uint64_t ms = (nano_timestamp / 1000) % 1000000;
    ss << "." << std::setfill('0') << std::setw(6) << ms;
    
    std::string my_time_str = ss.str();
    
    // Simplification for local time string
    return {my_time_str, my_time_str}; 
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
