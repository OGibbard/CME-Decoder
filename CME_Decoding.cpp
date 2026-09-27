#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <set>
#include <vector>
#include <pcap.h>
#include <netinet/in.h>
#include <netinet/if_ether.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include <sys/stat.h>
#include <unistd.h>
#include "decode_functions.hpp"
#include "useful.hpp"
#include "order_book.hpp"

std::string decode_packet(int k, const uint8_t* payload, size_t length, BookMsg& book) {
    book.entries.clear();
    book.transact_time.clear();
    book.has_last_msg_seq = false;
    book.security_id = 0;
    book.last_msg_seq_num_processed = 0;
    book.num = k;
    book.template_id = 0;

    std::string packet;
    if (length < 22) {
        bool first = true;
        packet.push_back('{');
        put_int(packet, first, "Num", k);
        put_int(packet, first, "TextLength", static_cast<int64_t>(length) * 2);
        packet.push_back('}');
        return packet;
    }

    PacketHeader header;
    header.num = k;
    header.length = length;
    header.msg_seq_num = readLE<uint32_t>(payload, 0);
    header.sending_time = datetimeFromNano(readLE<uint64_t>(payload, 4)).second;
    header.msg_size = readLE<uint16_t>(payload, 12);
    header.block_length = readLE<uint16_t>(payload, 14);
    header.template_ID = readLE<uint16_t>(payload, 16);
    header.schema_id = readLE<uint16_t>(payload, 18);
    header.version = readLE<uint16_t>(payload, 20);

    book.template_id = header.template_ID;
    book.msg_seq_num = header.msg_seq_num;
    book.sending_time = header.sending_time;

    const uint8_t* message = payload + 22;
    bool first = true;
    packet.push_back('{');
    switch (header.template_ID) {
        case 4: decode_label(packet, first, header, "ChannelReset4"); break;
        case 12: decode_label(packet, first, header, "AdminHeartbeat12"); break;
        case 15: decode_label(packet, first, header, "AdminLogin15"); break;
        case 16: decode_label(packet, first, header, "AdminLogout16"); break;
        case 30: decode30(packet, first, header, message); break;
        case 37: decode37(packet, first, header, message); break;
        case 39: decode_label(packet, first, header, "QuoteRequest39"); break;
        case 46: decode46(packet, first, header, message, book); break;
        case 47: decode47(packet, first, header, message); break;
        case 48: decode48(packet, first, header, message); break;
        case 49: decode49(packet, first, header, message); break;
        case 50: decode50(packet, first, header, message); break;
        case 51: decode51(packet, first, header, message); break;
        case 52: decode52(packet, first, header, message, book); break;
        case 53: decode_label(packet, first, header, "SnapshotFullRefreshOrderBook53"); break;
        case 54: decode_label(packet, first, header, "MDInstrumentDefinitionFuture54"); break;
        case 55: decode_label(packet, first, header, "MDInstrumentDefinitionOption55"); break;
        case 56: decode_label(packet, first, header, "MDInstrumentDefinitionSpread56"); break;
        case 57: decode_label(packet, first, header, "MDInstrumentDefinitionFixedIncome57"); break;
        case 58: decode_label(packet, first, header, "MDInstrumentDefinitionRepo58"); break;
        case 59: decode_label(packet, first, header, "SnapshotRefreshTopOrders59"); break;
        case 60: decode_label(packet, first, header, "SecurityStatusWorkup60"); break;
        case 61: decode_label(packet, first, header, "SnapshotFullRefreshTCP61"); break;
        case 62: decode_label(packet, first, header, "CollateralMarketValue62"); break;
        case 63: decode_label(packet, first, header, "MDInstrumentDefinitionFX63"); break;
        case 64: decode_label(packet, first, header, "MDIncrementalRefreshBookLongQty64"); break;
        case 65: decode_label(packet, first, header, "MDIncrementalRefreshTradeSummaryLongQty65"); break;
        case 66: decode_label(packet, first, header, "MDIncrementalRefreshVolumeLongQty66"); break;
        case 67: decode_label(packet, first, header, "MDIncrementalRefreshSessionStatisticsLongQty67"); break;
        case 68: decode_label(packet, first, header, "SnapshotFullRefreshTCPLongQty68"); break;
        case 69: decode_label(packet, first, header, "SnapshotFullRefreshLongQty69"); break;
        default: decode_label(packet, first, header, "Unknown"); break;
    }
    packet.push_back('}');
    return packet;
}

void print_usage(const char* argv0) {
    std::cerr << "Usage: " << argv0
              << " <pcap_file> [max_packets] [-o decoded.json] [--book order_book.json] [--snapshot snap.pcap]\n\n"
              << "Options:\n"
              << "  -o, --output <path>      Decoded JSONL output (default: decoded.json)\n"
              << "  -b, --book <path>        Order book JSONL output (default: order_book.json)\n"
              << "  -s, --snapshot <path>    Snapshot PCAP used to seed the book\n"
              << "  -h, --help               Show this help\n";
}

bool next_udp_payload(pcap_t* handle, std::vector<uint8_t>& payload) {
    struct pcap_pkthdr* header;
    const u_char* packetBuf;
    while (pcap_next_ex(handle, &header, &packetBuf) >= 0) {
        struct ether_header* eth_header = (struct ether_header*) packetBuf;
        if (ntohs(eth_header->ether_type) != ETHERTYPE_IP) {
            continue;
        }

        const u_char* ip_header_bytes = packetBuf + sizeof(struct ether_header);
        struct ip* ip_hdr = (struct ip*) ip_header_bytes;
        int ip_header_len = ip_hdr->ip_hl * 4;
        if (ip_hdr->ip_p != IPPROTO_UDP) {
            continue;
        }

        const u_char* udp_header_bytes = ip_header_bytes + ip_header_len;
        int udp_header_len = sizeof(struct udphdr);
        const u_char* udp_payload = udp_header_bytes + udp_header_len;
        int payload_len = ntohs(((struct udphdr*)udp_header_bytes)->uh_ulen) - udp_header_len;
        if (payload_len <= 0) {
            continue;
        }

        payload.assign(udp_payload, udp_payload + payload_len);
        return true;
    }
    return false;
}

int seed_order_book(const std::string& snapshot_path, OrderBook& order_book, std::ofstream& book_file) {
    char errbuf[PCAP_ERRBUF_SIZE];
    pcap_t* handle = pcap_open_offline(snapshot_path.c_str(), errbuf);
    if (handle == nullptr) {
        std::cerr << "Error opening snapshot file: " << errbuf << std::endl;
        return 1;
    }

    std::vector<uint8_t> payload;
    std::set<int32_t> seen;
    int examined = 0;
    int seeded = 0;
    int k = 0;

    while (next_udp_payload(handle, payload)) {
        examined++;
        BookMsg book_msg;
        decode_packet(k, payload.data(), payload.size(), book_msg);
        k++;
        if (book_msg.template_id != 52) {
            if (seeded == 0 && examined > 1000) {
                break;
            }
            continue;
        }

        const int32_t security_id = book_msg.security_id;
        if (seen.count(security_id)) {
            break;
        }
        seen.insert(security_id);

        for (int32_t id : order_book.applySnapshot(book_msg)) {
            book_file << order_book.snapshot(id, book_msg) << "\n";
            seeded++;
        }
    }

    pcap_close(handle);
    if (seeded == 0) {
        std::cerr << "Snapshot file has no SnapshotFullRefresh52 messages" << std::endl;
        return 1;
    }

    std::cout << "Seeded " << seeded << " instruments from snapshot" << std::endl;
    return 0;
}

void print_progress(long packets, int pct, bool done) {
    if (!isatty(STDOUT_FILENO)) {
        if (done || packets % 10000 == 0) {
            std::cout << "Processed " << packets << " packets (" << pct << "%)" << std::endl;
        }
        return;
    }

    const int width = 30;
    const int filled = pct * width / 100;
    std::cout << '\r' << '[';
    for (int i = 0; i < width; ++i) {
        std::cout << (i < filled ? '#' : '-');
    }
    std::cout << "] " << pct << "%  " << packets << " packets";
    if (done) {
        std::cout << '\n';
    }
    std::cout << std::flush;
}

int progress_percent(long packets, long max_packets, int fd, off_t file_size) {
    int pct = 0;
    if (fd >= 0 && file_size > 0) {
        const off_t pos = lseek(fd, 0, SEEK_CUR);
        if (pos > 0) {
            pct = static_cast<int>(std::min<off_t>(100, pos * 100 / file_size));
        }
    }
    if (max_packets > 0) {
        const int packet_pct = static_cast<int>(std::min(100L, packets * 100 / max_packets));
        pct = std::max(pct, packet_pct);
    }
    return pct;
}

int main(int argc, char* argv[]) {
    std::string pcap_file;
    std::string out_path = "decoded.json";
    std::string book_path = "order_book.json";
    std::string snapshot_path;
    long max_packets = 1000000;
    bool have_max = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            return 0;
        }
        if (arg == "-o" || arg == "--output" || arg == "-b" || arg == "--book" || arg == "-s" || arg == "--snapshot") {
            if (i + 1 >= argc) {
                print_usage(argv[0]);
                return 1;
            }
            if (arg == "-o" || arg == "--output") {
                out_path = argv[++i];
            } else if (arg == "-s" || arg == "--snapshot") {
                snapshot_path = argv[++i];
            } else {
                book_path = argv[++i];
            }
            continue;
        }
        if (pcap_file.empty()) {
            pcap_file = arg;
            continue;
        }
        if (!have_max) {
            max_packets = std::stol(arg);
            have_max = true;
            continue;
        }
        std::cerr << "Unexpected argument: " << arg << std::endl;
        print_usage(argv[0]);
        return 1;
    }

    if (pcap_file.empty()) {
        print_usage(argv[0]);
        return 1;
    }

    char errbuf[PCAP_ERRBUF_SIZE];
    pcap_t* handle = pcap_open_offline(pcap_file.c_str(), errbuf);
    if (handle == nullptr) {
        std::cerr << "Error opening pcap file: " << errbuf << std::endl;
        return 1;
    }

    struct stat st;
    const off_t file_size = (stat(pcap_file.c_str(), &st) == 0) ? st.st_size : 0;
    const int pcap_fd = pcap_fileno(handle);

    std::ofstream out_file(out_path);
    std::ofstream book_file(book_path);
    if (!out_file || !book_file) {
        std::cerr << "Error opening output file(s)" << std::endl;
        pcap_close(handle);
        return 1;
    }
    OrderBook order_book;
    if (!snapshot_path.empty() && seed_order_book(snapshot_path, order_book, book_file) != 0) {
        pcap_close(handle);
        return 1;
    }

    struct pcap_pkthdr* header;
    const u_char* packetBuf;

    int k = 0;
    int last_pct = -1;
    while (pcap_next_ex(handle, &header, &packetBuf) >= 0) {
        if (k >= max_packets) break;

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

        BookMsg book_msg;
        std::string result = decode_packet(k, payload, payload_len, book_msg);
        out_file << result << "\n";

        std::set<int32_t> changed_books = order_book.apply(book_msg);
        for (int32_t security_id : changed_books) {
            book_file << order_book.snapshot(security_id, book_msg) << "\n";
        }
        
        k++;
        if (k % 500 == 0) {
            const int pct = progress_percent(k, max_packets, pcap_fd, file_size);
            if (pct != last_pct || k % 10000 == 0) {
                last_pct = pct;
                print_progress(k, pct, false);
            }
        }
    }

    print_progress(k, 100, true);
    pcap_close(handle);
    out_file.close();
    book_file.close();

    std::cout << "Done! Total packets: " << k << std::endl;
    std::cout << "Decoded messages written to " << out_path << std::endl;
    std::cout << "Order book snapshots written to " << book_path << std::endl;
    return 0;
}
