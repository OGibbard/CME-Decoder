#include <iostream>
#include <fstream>
#include <string>
#include <pcap.h>
#include <netinet/in.h>
#include <netinet/if_ether.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include "json.hpp"
#include "decode_functions.hpp"
#include "useful.hpp"
#include "order_book.hpp"

using json = nlohmann::json;

json decode_packet(int k, const uint8_t* payload, size_t length) {
    json packet;
    packet["Num"] = k;
    
    packet["TextLength"] = length * 2; 

    if (length < 22) {
        return packet;
    }

    packet["MsgSeqNum"] = readLE<uint32_t>(payload, 0);
    packet["SendingTime"] = datetimeFromNano(readLE<uint64_t>(payload, 4)).second;

    json current_packet;
    json current_message;

    uint16_t msg_size = readLE<uint16_t>(payload, 12);
    current_packet["MsgSize"] = msg_size;
    current_packet["BlockLength"] = readLE<uint16_t>(payload, 14);
    uint16_t template_ID = readLE<uint16_t>(payload, 16);
    current_packet["TemplateID"] = template_ID;
    current_packet["SchemaID"] = readLE<uint16_t>(payload, 18);
    current_packet["Version"] = readLE<uint16_t>(payload, 20);

    const uint8_t* message = payload + 22;
    size_t message_len = length - 22;

    switch (template_ID) {
        case 4: current_message["MessageType"] = "ChannelReset4"; break;
        case 12: current_message["MessageType"] = "AdminHeartbeat12"; break;
        case 15: current_message["MessageType"] = "AdminLogin15"; break;
        case 16: current_message["MessageType"] = "AdminLogout16"; break;
        case 30: 
            current_message["MessageType"] = "SecurityStatus30"; 
            current_message.update(decode30(message, message_len));
            break;
        case 37: 
            current_message["MessageType"] = "MDIncrementalRefreshVolume37"; 
            current_message.update(decode37(message, message_len));
            break;
        case 39: current_message["MessageType"] = "QuoteRequest39"; break;
        case 46: 
            current_message["MessageType"] = "MDIncrementalRefreshBook46"; 
            current_message.update(decode46(message, message_len));
            break;
        case 47: 
            current_message["MessageType"] = "MDIncrementalRefreshOrderBook47"; 
            current_message.update(decode47(message, message_len));
            break;
        case 48: 
            current_message["MessageType"] = "MDIncrementalRefreshTradeSummary48"; 
            current_message.update(decode48(message, message_len));
            break;
        case 49: 
            current_message["MessageType"] = "MDIncrementalRefreshDailyStatistics49"; 
            current_message.update(decode49(message, message_len));
            break;
        case 50: 
            current_message["MessageType"] = "MDIncrementalRefreshLimitsBanding50"; 
            current_message.update(decode50(message, message_len));
            break;
        case 51: 
            current_message["MessageType"] = "MDIncrementalRefreshSessionStatistics51"; 
            current_message.update(decode51(message, message_len));
            break;
        case 52: current_message["MessageType"] = "SnapshotFullRefresh52"; break;
        case 53: current_message["MessageType"] = "SnapshotFullRefreshOrderBook53"; break;
        case 54: current_message["MessageType"] = "MDInstrumentDefinitionFuture54"; break;
        case 55: current_message["MessageType"] = "MDInstrumentDefinitionOption55"; break;
        case 56: current_message["MessageType"] = "MDInstrumentDefinitionSpread56"; break;
        case 57: current_message["MessageType"] = "MDInstrumentDefinitionFixedIncome57"; break;
        case 58: current_message["MessageType"] = "MDInstrumentDefinitionRepo58"; break;
        case 59: current_message["MessageType"] = "SnapshotRefreshTopOrders59"; break;
        case 60: current_message["MessageType"] = "SecurityStatusWorkup60"; break;
        case 61: current_message["MessageType"] = "SnapshotFullRefreshTCP61"; break;
        case 62: current_message["MessageType"] = "CollateralMarketValue62"; break;
        case 63: current_message["MessageType"] = "MDInstrumentDefinitionFX63"; break;
        case 64: current_message["MessageType"] = "MDIncrementalRefreshBookLongQty64"; break;
        case 65: current_message["MessageType"] = "MDIncrementalRefreshTradeSummaryLongQty65"; break;
        case 66: current_message["MessageType"] = "MDIncrementalRefreshVolumeLongQty66"; break;
        case 67: current_message["MessageType"] = "MDIncrementalRefreshSessionStatisticsLongQty67"; break;
        case 68: current_message["MessageType"] = "SnapshotFullRefreshTCPLongQty68"; break;
        case 69: current_message["MessageType"] = "SnapshotFullRefreshLongQty69"; break;
        default: current_message["MessageType"] = "Unknown"; break;
    }

    packet.update(current_packet);
    packet.update(current_message);
    return packet;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <pcap_file> [max_packets]" << std::endl;
        return 1;
    }

    std::string pcap_file = argv[1];
    long max_packets = 1000000;
    if (argc >= 3) {
        max_packets = std::stol(argv[2]);
    }

    char errbuf[PCAP_ERRBUF_SIZE];
    pcap_t* handle = pcap_open_offline(pcap_file.c_str(), errbuf);
    if (handle == nullptr) {
        std::cerr << "Error opening pcap file: " << errbuf << std::endl;
        return 1;
    }

    std::ofstream out_file("output_dpkt_cpp.json");
    std::ofstream book_file("order_book_cpp.json");
    OrderBook order_book;

    struct pcap_pkthdr* header;
    const u_char* packetBuf;
    
    int k = 0;
    while (pcap_next_ex(handle, &header, &packetBuf) >= 0) {
        if (k > max_packets) break;

        // Strip Ethernet header
        struct ether_header* eth_header = (struct ether_header*) packetBuf;
        if (ntohs(eth_header->ether_type) != ETHERTYPE_IP) {
            continue;
        }

        // Strip IP header
        const u_char* ip_header_bytes = packetBuf + sizeof(struct ether_header);
        struct ip* ip_hdr = (struct ip*) ip_header_bytes;
        int ip_header_len = ip_hdr->ip_hl * 4;
        
        if (ip_hdr->ip_p != IPPROTO_UDP) {
            continue;
        }

        // Strip UDP header
        const u_char* udp_header_bytes = ip_header_bytes + ip_header_len;
        int udp_header_len = sizeof(struct udphdr);

        const u_char* payload = udp_header_bytes + udp_header_len;
        int payload_len = ntohs(((struct udphdr*)udp_header_bytes)->uh_ulen) - udp_header_len;

        if (payload_len <= 0) continue;

        json result = decode_packet(k, payload, payload_len);
        
        out_file << result.dump() << "\n";

        std::set<int32_t> changed_books = order_book.apply(result);
        for (int32_t security_id : changed_books) {
            book_file << order_book.snapshot(security_id, result).dump() << "\n";
        }
        
        k++;
        if (k % 10000 == 0) {
            std::cout << "Processed " << k << " packets..." << std::endl;
        }
    }

    pcap_close(handle);
    out_file.close();
    book_file.close();

    std::cout << "Done! Total packets: " << k << std::endl;
    std::cout << "Decoded messages written to output_dpkt_cpp.json" << std::endl;
    std::cout << "Order book snapshots written to order_book_cpp.json" << std::endl;
    return 0;
}
