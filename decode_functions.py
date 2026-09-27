from useful import datetimeFromNano
import datetime

match_event_indicator = {
    0: "LastTradeMsg",
    1: "LastVolumeMsg",
    2: "LastQuoteMsg",
    3: "LastStatsMsg",
    4: "LastImpliedMsg",
    5: "RecoveryMsg",
    6: "Reserved",
    7: "EndOfEvent"
}

MDUpdateAction = {
    0: "New",
    1: "Change",
    2: "Delete",
    3: "DeleteThru",
    4: "DeleteFrom",
    5: "Overlay"
}

MDEntryTypeBook = {
    '0': "Bid", 
    '1': "Offer", 
    'E': "ImpliedBid", 
    'F': "ImpliedOffer", 
    'J': "BookReset",
    'w': "MarketBestOffer",
    'x': "MarketBestBid"
}

OrderUpdateAction = {
    0: "New",
    1: "Update",
    2: "Delete"
}

MDEntryType = {
    '0': "Bid",
    '1': "Offer",
    '2': "Trade",
    '4': "OpenPrice",
    '6': "SettlementPrice",
    '7': "TradingSessionHighPrice",
    '8': "TradingSessionLowPrice",
    '9': "VWAP",
    'B': "ClearedVolume",
    'C': "OpenInterest",
    'E': "ImpliedBid",
    'F': "ImpliedOffer",
    'J': "BookReset",
    'N': "SessionHighBid",
    'O': "SessionLowOffer",
    'W': "FixingPrice",
    'e': "ElectronicVolume",
    'g': "ThresholdLimitsandPriceBandVariation",
    'w': "MarketBestOffer",
    'x': "MarketBestBid"
}

SettlPriceType = {
    0: ("Final", "Preliminary"),
    1: ("Actual", "Theoretical"),
    2: ("SettlementAtTradingTick", "SettlementAtClearingTick"),
    3: ("Intraday", "Undefined"),
    7: ("NotNull", "IsNull")
}

OpenCloseSettlFlag = {
    0: "DailyOpenPrice",
    5: "IndicativeOpeningPrice",
    100: "IntradayVWAP",
    101: "RepoAverage8_30AM",
    102: "RepoAverage10AM",
    103: "PrevSessionRepoAverage10AM"
}

AggressorSide = {
    0: "No Aggressor",
    1: "Buy",
    2: "Sell"
}

def decode30(message):
    result = {}
    _, result['TransactTime'] = datetimeFromNano(int.from_bytes(bytes.fromhex(message[:16]), "little"))
    result['SecurityGroup'] = bytes.fromhex(message[16:28]).decode('ascii').rstrip('\x00')
    result['Asset'] = bytes.fromhex(message[28:40]).decode('ascii').rstrip('\x00')
    result['SecurityID'] = int.from_bytes(bytes.fromhex(message[40:48]), "little", signed=True)
    result['TradeDate'] = int.from_bytes(bytes.fromhex(message[48:52]), "little")
    result['MatchEventIndicator'] = int.from_bytes(bytes.fromhex(message[52:54]), "little")
    result['SecurityTradingStatus'] = int.from_bytes(bytes.fromhex(message[54:56]), "little")
    result['HaltReason'] = int.from_bytes(bytes.fromhex(message[56:58]), "little")
    result['SecurityTradingEvent'] = int.from_bytes(bytes.fromhex(message[58:60]), "little")
    return result

def decode37(message):
    result = {}
    _, result['TransactTime'] = datetimeFromNano(int.from_bytes(bytes.fromhex(message[0:16]), "little"))
    bitfield_map = bin(int.from_bytes(bytes.fromhex(message[16:18]), "little"))[2:].zfill(8)
    for k in range(8):
        if bitfield_map[-1-k] == '1':
            result[match_event_indicator[k]] = True

    result['MDEntriesBlockLength'] = int.from_bytes(bytes.fromhex(message[22:26]), "little")
    num_md_entries = int.from_bytes(bytes.fromhex(message[26:28]), "little")
    result['NoMDEntries'] = num_md_entries

    result['MDEntries'] = []
    
    cursor = 28

    md_entry_block_size = 32
    for _ in range(num_md_entries):
        current_entry = {}
        entry_data = message[cursor : cursor + md_entry_block_size]

        mantissa = int.from_bytes(bytes.fromhex(entry_data[0:8]), "little", signed=True)
        current_entry['MDEntrySize'] = mantissa if mantissa != 2147483647 else None

        current_entry['SecurityID'] = int.from_bytes(bytes.fromhex(entry_data[8:16]), "little", signed=True)
        current_entry['RptSeq'] = int.from_bytes(bytes.fromhex(entry_data[16:24]), "little")
        
        action_val = int.from_bytes(bytes.fromhex(entry_data[24:26]), "little")
        current_entry['MDUpdateAction'] = MDUpdateAction.get(action_val, f"Unknown ({action_val})")

        current_entry['MDEntryType'] = "Electronic Volume"
        
        result['MDEntries'].append(current_entry)
        cursor += md_entry_block_size
    
    return result

def decode46(message):
    result = {}
    _, result['TransactTime'] = datetimeFromNano(int.from_bytes(bytes.fromhex(message[0:16]), "little"))
    bitfield_map = bin(int.from_bytes(bytes.fromhex(message[16:18]), "little"))[2:].zfill(8)
    for k in range(8):
        if bitfield_map[-1-k] == '1':
            result[match_event_indicator[k]] = True

    result['MDEntriesBlockLength'] = int.from_bytes(bytes.fromhex(message[22:26]), "little")
    num_md_entries = int.from_bytes(bytes.fromhex(message[26:28]), "little")
    result['NoMDEntries'] = num_md_entries

    result['MDEntries'] = []
    cursor = 28

    md_entry_block_size = 64
    for _ in range(num_md_entries):
        current_entry = {}
        entry_data = message[cursor : cursor + md_entry_block_size]

        mantissa = int.from_bytes(bytes.fromhex(entry_data[0:16]), "little", signed=True)
        current_entry['MDEntryPx'] = mantissa / 1_000_000_000.0

        mantissa = int.from_bytes(bytes.fromhex(entry_data[16:24]), "little", signed=True)
        current_entry['MDEntrySize'] = mantissa if mantissa != 2147483647 else None

        current_entry['SecurityID'] = int.from_bytes(bytes.fromhex(entry_data[24:32]), "little", signed=True)
        current_entry['RptSeq'] = int.from_bytes(bytes.fromhex(entry_data[32:40]), "little")

        mantissa = int.from_bytes(bytes.fromhex(entry_data[40:48]), "little", signed=True)
        current_entry['NumberOfOrders'] = mantissa if mantissa != 2147483647 else None

        current_entry['MDPriceLevel'] = int.from_bytes(bytes.fromhex(entry_data[48:50]), "little")
        
        action_val = int.from_bytes(bytes.fromhex(entry_data[50:52]), "little")
        current_entry['MDUpdateAction'] = MDUpdateAction.get(action_val, f"Unknown ({action_val})")
        
        type_char = bytes.fromhex(entry_data[52:54]).decode('ascii')
        current_entry['MDEntryType'] = MDEntryTypeBook.get(type_char, f"Unknown ({type_char})")

        mantissa = int.from_bytes(bytes.fromhex(entry_data[54:62]), "little", signed=True)
        current_entry['TradeableSize'] = mantissa if mantissa != 2147483647 else None
        
        result['MDEntries'].append(current_entry)
        # print(current_entry)
        cursor += md_entry_block_size

    # print(message[cursor:])

    cursor += 0
    # num_order_id_entries = int.from_bytes(bytes.fromhex(message[cursor:cursor+2]), "little")
    # print(f"Num Order ID Entries: {num_order_id_entries}")
    result['OrderIDEntries'] = []
    result['OrderIDEntriesBlockLength'] = int.from_bytes(bytes.fromhex(message[cursor:cursor+4]), "little")
    num_order_id_entries = int.from_bytes(bytes.fromhex(message[cursor+4:cursor+6]), "little")
    result['NoOrderIDEntries'] = num_order_id_entries

    order_id_entry_block_size = 48
    for _ in range(num_order_id_entries):

        current_entry = {}
        entry_data = message[cursor : cursor + order_id_entry_block_size]

        current_entry['OrderID'] = int.from_bytes(bytes.fromhex(entry_data[0:16]), "little")

        mantissa = int.from_bytes(bytes.fromhex(entry_data[16:32]), "little")
        current_entry['MDOrderPriority'] = mantissa if mantissa != 18446744073709551615 else None

        mantissa = int.from_bytes(bytes.fromhex(entry_data[32:40]), "little", signed=True)
        current_entry['MDDisplayQty'] = mantissa if mantissa != 2147483647 else None

        mantissa = int.from_bytes(bytes.fromhex(entry_data[40:42]), "little")
        current_entry['ReferenceID'] = mantissa if mantissa != 4294967295 else None
        
        action_val = int.from_bytes(bytes.fromhex(entry_data[42:44]), "little")
        current_entry['OrderUpdateAction'] = OrderUpdateAction.get(action_val, f"Unknown ({action_val})")

        result['OrderIDEntries'].append(current_entry)
        cursor += order_id_entry_block_size
        # print(current_entry)

    return result

def decode47(message):

    result = {}

    _, result['TransactTime'] = datetimeFromNano(int.from_bytes(bytes.fromhex(message[:16]), "little"))
    bitfield_map = bin(int.from_bytes(bytes.fromhex(message[16:18]), "little"))[2:].zfill(8)
    for k in range(8):
        if bitfield_map[-1-k] == '1':
            result[match_event_indicator[k]] = True
    block_length = int.from_bytes(bytes.fromhex(message[20:24]))
    result['BlockLength'] = block_length
    result['NoMDEntries'] = int.from_bytes(bytes.fromhex(message[24:28]))

    cursor = 28
    result['Entries'] = []

    for _ in range(result['NoMDEntries']):
        current_entry = {}
        entry_data = message[cursor:cursor+80]
        num = int.from_bytes(bytes.fromhex(entry_data[0:16]), "little")
        if num == 18446744073709551615:
            current_entry['OrderID'] = None
        else:
            current_entry['OrderID'] = num
        num = int.from_bytes(bytes.fromhex(entry_data[16:32]), "little")
        if num == 18446744073709551615:
            current_entry['MDOrderPriority'] = None
        else:
            current_entry['MDOrderPriority'] = int.from_bytes(bytes.fromhex(entry_data[16:32]), "little")
        mantissa = int.from_bytes(bytes.fromhex(entry_data[32:48]), "little", signed=True)
        if mantissa == 9223372036854775807:
            current_entry['MDEntryPx'] = None
        else:
            current_entry['MDEntryPx'] = mantissa / 1_000_000_000.0

        num = int.from_bytes(bytes.fromhex(entry_data[48:56]), "little")
        if num == 4294967295:
            current_entry['MDDisplayQty'] = None
        else:
            current_entry['MDDisplayQty'] = num
        current_entry['SecurityID'] = int.from_bytes(bytes.fromhex(entry_data[56:64]), "little")
        action_val = int.from_bytes(bytes.fromhex(entry_data[64:66]), "little")
        current_entry['MDUpdateAction'] = MDUpdateAction.get(action_val, f"Unknown ({action_val})")
        type_char = bytes.fromhex(entry_data[66:68]).decode('ascii')
        current_entry['MDEntryType'] = MDEntryTypeBook.get(type_char, f"Unknown ({type_char})")
        
        result['Entries'].append(current_entry)
        cursor += 80

    return result

def decode48(message):
    result = {}
    _, result['TransactTime'] = datetimeFromNano(int.from_bytes(bytes.fromhex(message[0:16]), "little"))
    bitfield_map = bin(int.from_bytes(bytes.fromhex(message[16:18]), "little"))[2:].zfill(8)
    for k in range(8):
        if bitfield_map[-1-k] == '1':
            result[match_event_indicator[k]] = True

    result['MDEntriesBlockLength'] = int.from_bytes(bytes.fromhex(message[22:26]), "little")
    num_md_entries = int.from_bytes(bytes.fromhex(message[26:28]), "little")
    result['NoMDEntries'] = num_md_entries

    result['MDEntries'] = []
    
    cursor = 28
    md_entry_block_size = 64
    for _ in range(num_md_entries):
        current_entry = {}
        entry_data = message[cursor : cursor + md_entry_block_size]

        mantissa = int.from_bytes(bytes.fromhex(entry_data[0:16]), "little", signed=True)
        current_entry['MDEntryPx'] = mantissa / 1_000_000_000.0

        mantissa = int.from_bytes(bytes.fromhex(entry_data[16:24]), "little", signed=True)
        current_entry['MDEntrySize'] = mantissa if mantissa != 2147483647 else None

        current_entry['SecurityID'] = int.from_bytes(bytes.fromhex(entry_data[24:32]), "little", signed=True)
        current_entry['RptSeq'] = int.from_bytes(bytes.fromhex(entry_data[32:40]), "little")

        mantissa = int.from_bytes(bytes.fromhex(entry_data[40:48]), "little", signed=True)
        current_entry['NumberOfOrders'] = mantissa if mantissa != 2147483647 else None

        aggressor_val = int.from_bytes(bytes.fromhex(entry_data[48:50]), "little")
        current_entry['AggressorSide'] = AggressorSide.get(aggressor_val, f"Unknown ({aggressor_val})")
        
        action_val = int.from_bytes(bytes.fromhex(entry_data[50:52]), "little")
        current_entry['MDUpdateAction'] = MDUpdateAction.get(action_val, f"Unknown ({action_val})")

        trade_entry_id = int.from_bytes(bytes.fromhex(entry_data[52:60]), "little")
        current_entry['MDTradeEntryID'] = trade_entry_id if trade_entry_id != 4294967295 else None

        current_entry['MDEntryType'] = 'Trade'
        
        result['MDEntries'].append(current_entry)
        cursor += md_entry_block_size

    result['OrderIDEntries'] = []
    result['OrderIDEntriesBlockLength'] = int.from_bytes(bytes.fromhex(message[cursor:cursor+4]), "little")
    num_order_id_entries = int.from_bytes(bytes.fromhex(message[cursor+4:cursor+6]), "little")
    result['NoOrderIDEntries'] = num_order_id_entries
    
    cursor += 6

    order_id_entry_block_size = 32
    for _ in range(num_order_id_entries):
        current_entry = {}
        entry_data = message[cursor : cursor + order_id_entry_block_size]

        current_entry['OrderID'] = int.from_bytes(bytes.fromhex(entry_data[0:16]), "little")
        
        mantissa = int.from_bytes(bytes.fromhex(entry_data[16:24]), "little", signed=True)
        current_entry['LastQty'] = mantissa if mantissa != 2147483647 else None

        result['OrderIDEntries'].append(current_entry)
        cursor += order_id_entry_block_size
    
    return result

def decode49(message):
    result = {}
    _, result['TransactTime'] = datetimeFromNano(int.from_bytes(bytes.fromhex(message[:16]), "little"))

    bitfield_map = bin(int.from_bytes(bytes.fromhex(message[16:18]), "little"))[2:].zfill(8)
    for k in range(8):
        if bitfield_map[-1-k] == '1':
            result[match_event_indicator[k]] = True

    result['BlockLength'] = int.from_bytes(bytes.fromhex(message[22:26]), "little")
    result['NumInGroup'] = int.from_bytes(bytes.fromhex(message[26:28]), "little")

    cursor = 28
    result['Entries'] = []

    for _ in range(result['NumInGroup']):
        current_entry = {}
        entry_data = message[cursor:cursor+64]

        mantissa = int.from_bytes(bytes.fromhex(entry_data[0:16]), "little", signed=True)
        current_entry['MDEntryPx'] = mantissa / 1_000_000_000.0 if mantissa != 9223372036854775807 else None

        mantissa = int.from_bytes(bytes.fromhex(entry_data[16:24]), "little", signed=True)
        current_entry['MDEntrySize'] = mantissa if mantissa != 2147483647 else None

        current_entry['SecurityID'] = int.from_bytes(bytes.fromhex(entry_data[24:32]), "little", signed=True)
        current_entry['RptSeq'] = int.from_bytes(bytes.fromhex(entry_data[32:40]), "little")

        trading_reference_date = int.from_bytes(bytes.fromhex(entry_data[40:44]), "little")
        current_entry['TradeReferenceDate'] = str(datetime.date(1970,1,1) + datetime.timedelta(days=trading_reference_date) if trading_reference_date != 65535 else None)

        bitfield_map = bin(int.from_bytes(bytes.fromhex(entry_data[44:46]), "little"))[2:].zfill(8)
        trade_details = []
        for k in [0,1,2,3,7]:
            trade_details.append(SettlPriceType.get(k, "Unknown")[int(bitfield_map[-1-k])])
        current_entry['TradeDetails'] = trade_details

                
        current_entry['MDUpdateAction'] = MDUpdateAction.get(int.from_bytes(bytes.fromhex(entry_data[46:48]), "little"), "Unknown")
        current_entry['MDEntryType'] = MDEntryType.get(bytes.fromhex(entry_data[48:50]).decode('ascii'), "Unknown")
        
        result['Entries'].append(current_entry)
        cursor += 64
    
    return result

def decode50(message):

    result = {}

    _, result['TransactTime'] = datetimeFromNano(int.from_bytes(bytes.fromhex(message[:16]), "little"))
    bitfield_map = bin(int.from_bytes(bytes.fromhex(message[16:18]), "little"))[2:].zfill(8)
    for k in range(8):
        if bitfield_map[-1-k] == '1':
            result[match_event_indicator[k]] = True
    result['BlockLength'] = int.from_bytes(bytes.fromhex(message[22:26]), "little")
    result['NumInGroup'] = int.from_bytes(bytes.fromhex(message[26:28]), "little")

    cursor = 28
    result['Entries'] = []

    for _ in range(result['NumInGroup']):
        current_entry = {}
        entry_data = message[cursor:cursor+64]
        mantissa = int.from_bytes(bytes.fromhex(entry_data[0:16]), "little", signed=True)
        if mantissa == 9223372036854775807:
            current_entry['HighLimitPrice'] = None
        else:
            current_entry['HighLimitPrice'] = mantissa / 1_000_000_000.0
        mantissa = int.from_bytes(bytes.fromhex(entry_data[16:32]), "little", signed=True)
        if mantissa == 9223372036854775807:
            current_entry['LowLimitPrice'] = None
        else:
            current_entry['LowLimitPrice'] = mantissa / 1_000_000_000.0
        mantissa = int.from_bytes(bytes.fromhex(entry_data[32:48]), "little", signed=True)
        if mantissa == 9223372036854775807:
            current_entry['MaxPriceVariation'] = None
        else:
            current_entry['MaxPriceVariation'] = mantissa / 1_000_000_000.0
        current_entry['SecurityID'] = int.from_bytes(bytes.fromhex(entry_data[48:56]), "little")
        current_entry['RptSeq'] = int.from_bytes(bytes.fromhex(entry_data[56:64]), "little")
        current_entry['MDUpdateAction'] = MDUpdateAction.get(0)
        current_entry['MDEntryType'] = MDEntryType.get("g")
        
        result['Entries'].append(current_entry)
        cursor += 64
    return result

def decode51(message):
    result = {}
    _, result['TransactTime'] = datetimeFromNano(int.from_bytes(bytes.fromhex(message[:16]), "little"))

    bitfield_map = bin(int.from_bytes(bytes.fromhex(message[16:18]), "little"))[2:].zfill(8)
    for k in range(8):
        if bitfield_map[-1-k] == '1':
            result[match_event_indicator[k]] = True

    result['BlockLength'] = int.from_bytes(bytes.fromhex(message[22:26]), "little")
    result['NumInGroup'] = int.from_bytes(bytes.fromhex(message[26:28]), "little")

    cursor = 28
    result['Entries'] = []

    for _ in range(result['NumInGroup']):
        current_entry = {}
        entry_data = message[cursor:cursor+48]

        mantissa = int.from_bytes(bytes.fromhex(entry_data[0:16]), "little", signed=True)
        current_entry['MDEntryPx'] = mantissa / 1_000_000_000.0

        current_entry['SecurityID'] = int.from_bytes(bytes.fromhex(entry_data[16:24]), "little", signed=True)
        current_entry['RptSeq'] = int.from_bytes(bytes.fromhex(entry_data[24:32]), "little")


        flag = int.from_bytes(bytes.fromhex(entry_data[32:34]), "little")
        current_entry['OpenCloseSettlFlag'] = OpenCloseSettlFlag.get(flag, "Unknown") if flag != 255 else None
        current_entry['MDUpdateAction'] = MDUpdateAction.get(int.from_bytes(bytes.fromhex(entry_data[34:36]), "little"), "Unknown")
        current_entry['MDEntryType'] = MDEntryType.get(bytes.fromhex(entry_data[36:38]).decode('ascii'), "Unknown")

        mantissa = int.from_bytes(bytes.fromhex(entry_data[38:46]), "little", signed=True)
        current_entry['MDEntrySize'] = mantissa if mantissa != 2147483647 else None

        result['Entries'].append(current_entry)
        cursor += 48
    
    return result

def decode52(message):
    result = {}
    result['LastMsgSeqNumProcessed'] = int.from_bytes(bytes.fromhex(message[0:8]), "little")
    result['TotNumReports'] = int.from_bytes(bytes.fromhex(message[8:16]), "little")
    result['SecurityID'] = int.from_bytes(bytes.fromhex(message[16:24]), "little", signed=True)
    result['RptSeq'] = int.from_bytes(bytes.fromhex(message[24:32]), "little")
    _, result['TransactTime'] = datetimeFromNano(int.from_bytes(bytes.fromhex(message[32:48]), "little"))
    _, result['LastUpdateTime'] = datetimeFromNano(int.from_bytes(bytes.fromhex(message[48:64]), "little"))
    result['TradeDate'] = int.from_bytes(bytes.fromhex(message[64:68]), "little")
    result['MDSecurityTradingStatus'] = int.from_bytes(bytes.fromhex(message[68:70]), "little")

    null64 = 9223372036854775807
    high_lim = int.from_bytes(bytes.fromhex(message[70:86]), "little", signed=True)
    result['HighLimitPrice'] = high_lim / 1_000_000_000.0 if high_lim != null64 else None
    low_lim = int.from_bytes(bytes.fromhex(message[86:102]), "little", signed=True)
    result['LowLimitPrice'] = low_lim / 1_000_000_000.0 if low_lim != null64 else None
    max_price_var = int.from_bytes(bytes.fromhex(message[102:118]), "little", signed=True)
    result['MaxPriceVariation'] = max_price_var / 1_000_000_000.0 if max_price_var != null64 else None

    result['MDEntriesBlockLength'] = int.from_bytes(bytes.fromhex(message[118:122]), "little")
    num_md_entries = int.from_bytes(bytes.fromhex(message[122:124]), "little")
    result['NoMDEntries'] = num_md_entries
    result['MDEntries'] = []

    cursor = 124
    block_size = 44
    for _ in range(num_md_entries):
        current_entry = {}
        entry_data = message[cursor:cursor + block_size]

        px = int.from_bytes(bytes.fromhex(entry_data[0:16]), "little", signed=True)
        current_entry['MDEntryPx'] = px / 1_000_000_000.0 if px != null64 else None

        size = int.from_bytes(bytes.fromhex(entry_data[16:24]), "little", signed=True)
        current_entry['MDEntrySize'] = size if size != 2147483647 else None

        num_orders = int.from_bytes(bytes.fromhex(entry_data[24:32]), "little", signed=True)
        current_entry['NumberOfOrders'] = num_orders if num_orders != 2147483647 else None

        price_level = int.from_bytes(bytes.fromhex(entry_data[32:34]), "little")
        current_entry['MDPriceLevel'] = price_level if price_level != 127 else None

        type_char = bytes.fromhex(entry_data[42:44]).decode('ascii', errors='replace')
        current_entry['MDEntryType'] = MDEntryType.get(type_char, "Unknown")

        result['MDEntries'].append(current_entry)
        cursor += block_size

    return result