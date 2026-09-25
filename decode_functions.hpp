#ifndef DECODE_FUNCTIONS_HPP
#define DECODE_FUNCTIONS_HPP

#include "json.hpp"
#include <cstdint>

using json = nlohmann::json;

json decode30(const uint8_t* message, size_t length);
json decode37(const uint8_t* message, size_t length);
json decode46(const uint8_t* message, size_t length);
json decode47(const uint8_t* message, size_t length);
json decode48(const uint8_t* message, size_t length);
json decode49(const uint8_t* message, size_t length);
json decode50(const uint8_t* message, size_t length);
json decode51(const uint8_t* message, size_t length);

#endif // DECODE_FUNCTIONS_HPP
