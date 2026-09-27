"""Python reference decoder using dpkt. Prefer the C++ cme_decoder for batch runs."""
import dpkt
from tqdm import tqdm
from useful import print_dict, datetimeFromNano
from collections import Counter
import datetime
import config
from decode_functions import *
from order_book import OrderBook
import json

num_packets = 100000

templates = [4,12,15,16,30,37,39,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69]

def decode_packet(k, hex_payload):
    packet = {'Num' :k}
    # hex_payload is already a hex string string
    text = hex_payload
    packet['TextLength'] = len(text)
    
    # Check if text length is sufficient for header
    if len(text) < 44: # 22 bytes header -> 44 hex chars
        return packet # Should probably handle error

    packet['MsgSeqNum'] = int.from_bytes(bytes.fromhex(text[:8]), "little")
    _, packet['SendingTime'] = datetimeFromNano(int.from_bytes(bytes.fromhex(text[8:24]), "little"))

    current_packet = {}
    current_message = {}
    msg_size = int.from_bytes(bytes.fromhex(text[24:28]), "little")
    current_packet['MsgSize'] = msg_size
    current_packet['BlockLength'] = int.from_bytes(bytes.fromhex(text[28:32]), "little")
    template_ID = int.from_bytes(bytes.fromhex(text[32:36]), "little")
    current_packet['TemplateID'] = template_ID
    current_packet['SchemaID'] = int.from_bytes(bytes.fromhex(text[36:40]), "little")
    current_packet['Version'] = int.from_bytes(bytes.fromhex(text[40:44]), "little")
    message = text[44:]
    # current_packet['Message'] = message
    match template_ID:
        case 4:
            current_message['MessageType'] = "ChannelReset4"
        case 12:
            current_message['MessageType'] = "AdminHeartbeat12"
            #Nothing to decode
        case 15:
            current_message['MessageType'] = "AdminLogin15"
        case 16:
            current_message['MessageType'] = "AdminLogout16"
        case 30:
            current_message['MessageType'] = "SecurityStatus30"
            current_message.update(decode30(message))
        case 37:
            current_message['MessageType'] = "MDIncrementalRefreshVolume37"
            current_message.update(decode37(message))
        case 39:
            current_message['MessageType'] = "QuoteRequest39"
        case 46:
            current_message['MessageType'] = "MDIncrementalRefreshBook46"
            current_message.update(decode46(message))
        case 47:
            current_message['MessageType'] = "MDIncrementalRefreshOrderBook47"
            current_message.update(decode47(message))
        case 48:
            current_message['MessageType'] = "MDIncrementalRefreshTradeSummary48"
            current_message.update(decode48(message))
        case 49:
            current_message['MessageType'] = "MDIncrementalRefreshDailyStatistics49"
            current_message.update(decode49(message))
        case 50:
            current_message['MessageType'] = "MDIncrementalRefreshLimitsBanding50"
            current_message.update(decode50(message))
        case 51:
            current_message['MessageType'] = "MDIncrementalRefreshSessionStatistics51"
            current_message.update(decode51(message))
        case 52:
            current_message['MessageType'] = "SnapshotFullRefresh52"
            current_message.update(decode52(message))
        case 53:
            current_message['MessageType'] = "SnapshotFullRefreshOrderBook53"
        case 54:
            current_message['MessageType'] = "MDInstrumentDefinitionFuture54"
        case 55:
            current_message['MessageType'] = "MDInstrumentDefinitionOption55"
        case 56:
            current_message['MessageType'] = "MDInstrumentDefinitionSpread56"
        case 57:
            current_message['MessageType'] = "MDInstrumentDefinitionFixedIncome57"
        case 58:
            current_message['MessageType'] = "MDInstrumentDefinitionRepo58"
        case 59:
            current_message['MessageType'] = "SnapshotRefreshTopOrders59"
        case 60:
            current_message['MessageType'] = "SecurityStatusWorkup60"
        case 61:
            current_message['MessageType'] = "SnapshotFullRefreshTCP61"
        case 62:
            current_message['MessageType'] = "CollateralMarketValue62"
        case 63:
            current_message['MessageType'] = "MDInstrumentDefinitionFX63"
        case 64:
            current_message['MessageType'] = "MDIncrementalRefreshBookLongQty64"
        case 65:
            current_message['MessageType'] = "MDIncrementalRefreshTradeSummaryLongQty65"
        case 66:
            current_message['MessageType'] = "MDIncrementalRefreshVolumeLongQty66"
        case 67:
            current_message['MessageType'] = "MDIncrementalRefreshSessionStatisticsLongQty67"
        case 68:
            current_message['MessageType'] = "SnapshotFullRefreshTCPLongQty68"
        case 69:
            current_message['MessageType'] = "SnapshotFullRefreshLongQty69"
        case _:
            current_message['MessageType'] = "Unknown"

    # packet['Message'] = current_message
    packet.update(current_packet)
    packet.update(current_message)
    # print("Current message: " + str(current_message))
    # print(current_index//2)

    return packet

templates_counter=[]

if __name__ == "__main__":
    order_book = OrderBook()
    
    with open("decoded.json", "w") as file, open("order_book.json", "w") as book_file, open(config.crude_file, 'rb') as f:
        pcap = dpkt.pcap.Reader(f)
        
        # tqdm(pcap) doesn't know total length easily without iterating, but we can wrap it
        k = 0
        for ts, buf in tqdm(pcap):
            if k > num_packets: break
            
            payload = dpkt.ethernet.Ethernet(buf).data.data.data.hex()
            
            result = decode_packet(k, payload) # k is 1-based in loop, python 0-based index match? original ranges 0..100000
            
            if 'TemplateID' in result:
                template_id = result['TemplateID']
                templates_counter.append(template_id)

            file.write(json.dumps(result))
            file.write('\n')

            for security_id in order_book.apply(result):
                book_file.write(json.dumps(order_book.snapshot(security_id, result)))
                book_file.write('\n')

            k += 1

    print(set(templates_counter))
