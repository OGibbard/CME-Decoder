#ifndef DECODE_FUNCTIONS_HPP
#define DECODE_FUNCTIONS_HPP

#include "order_book.hpp"
#include <cstdint>
#include <string>

struct PacketHeader {
    int num = 0;
    size_t length = 0;
    uint32_t msg_seq_num = 0;
    std::string sending_time;
    uint16_t msg_size = 0;
    uint16_t block_length = 0;
    uint16_t template_ID = 0;
    uint16_t schema_id = 0;
    uint16_t version = 0;
};

void decode_label(std::string& packet, bool& first, const PacketHeader& header, const char* message_type);
void decode30(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message);
void decode37(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message);
void decode46(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message, BookMsg& book);
void decode47(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message);
void decode48(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message);
void decode49(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message);
void decode50(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message);
void decode51(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message);
void decode52(std::string& packet, bool& first, const PacketHeader& header, const uint8_t* message, BookMsg& book);

#endif
