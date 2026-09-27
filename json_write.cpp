#include "useful.hpp"
#include "json.hpp"

void appendF64(std::string& buf, double value) {
    char tmp[64];
    char* end = nlohmann::detail::to_chars(tmp, tmp + sizeof(tmp), value);
    buf.append(tmp, static_cast<size_t>(end - tmp));
}
