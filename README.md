# CME Decoder

Offline CME MDP 3.0 (SBE) decoder for Ethernet/IP/UDP PCAPs. The C++ tool
(`libpcap`) is the main path; a `dpkt` Python prototype remains as a readable
reference. Not affiliated with CME Group.

```sh
brew install libpcap   # or: apt install libpcap-dev
make
./cme_decoder path/to/input.pcap
```

Decoded messages go to `decoded.json`. The market-by-price book goes to
`order_book.json`. A progress bar is printed while decoding.

```sh
./cme_decoder capture.pcap 100000
./cme_decoder capture.pcap -o decoded.json -b order_book.json
```

To start the book from the published snapshot, pass the channel's snapshot
PCAP. CME names the incremental feed `IA` and the market-by-price snapshot
`SA`. Decompress `.zst` files first.

```sh
zstd -d -o 315SA.pcap CMEGlobex.FXOptions.315SA-20221003.163000_CT.5min.AUR.pcap.zst
./cme_decoder CMEGlobex.FXOptions.315IA-20221004.AUR.pcap --snapshot 315SA.pcap
```

The decoder keeps the first snapshot cycle (`SnapshotFullRefresh52`). Each
instrument is written once, with the bid and offer ladder CME was publishing
and `MsgSeqNum` set to that snapshot's `LastMsgSeqNumProcessed`. Template 46
updates at or before that sequence are ignored. Later updates are applied on
top. Instruments missing from the snapshot still start from the incremental
feed alone. `SA` and `SB` are the two snapshot feeds; `SAMBO` and `SBMBO` are
market-by-order and are not used for this book.

## Requirements

**C++:** C++17 compiler, `make`, `libpcap`. `curl` only if `json.hpp` must be downloaded.

```sh
# macOS
brew install libpcap && make

# Debian/Ubuntu
sudo apt-get install build-essential libpcap-dev curl && make
```

**Python (optional):** edit `config.py` (`crude_file`), then:

```sh
python3 -m pip install dpkt tqdm pytz numpy
python3 CME_Decoding_dpkt.py
```

Writes `decoded.json` and `order_book.json`, the same files as the C++ decoder.

## What It Decodes

Every row includes: `Num`, `TextLength`, `MsgSeqNum`, `SendingTime`, `MsgSize`,
`BlockLength`, `TemplateID`, `SchemaID`, `Version`, `MessageType`.

Full field decoders:

| Template ID | Message type |
| --- | --- |
| `30` | `SecurityStatus30` |
| `37` | `MDIncrementalRefreshVolume37` |
| `46` | `MDIncrementalRefreshBook46` |
| `47` | `MDIncrementalRefreshOrderBook47` |
| `48` | `MDIncrementalRefreshTradeSummary48` |
| `49` | `MDIncrementalRefreshDailyStatistics49` |
| `50` | `MDIncrementalRefreshLimitsBanding50` |
| `51` | `MDIncrementalRefreshSessionStatistics51` |
| `52` | `SnapshotFullRefresh52` |

IDs `4`, `12`, `15`, `16`, `39`, and `53`–`69` are labelled by `MessageType` only.

## Repository Layout

| File | Purpose |
| --- | --- |
| `CME_Decoding.cpp` | C++ entry: PCAP → UDP payload → template dispatch → JSONL |
| `decode_functions.cpp` / `.hpp` | Field decoders for supported templates |
| `useful.cpp` / `.hpp` | Lookups, `readLE`, timestamps |
| `order_book.cpp` / `.hpp` | Market-by-price book, seeded from template `52` and updated from template `46` |
| `templates_FixBinary.xml` | CME SBE template reference |
| `Makefile` | Builds `cme_decoder` (fetches `json.hpp` if missing) |
| `CME_Decoding_dpkt.py` | Python reference decoder |
| `decode_functions.py`, `useful.py`, `order_book.py` | Python helpers |
| `config.py` | PCAP path for the Python script |
| `json.hpp` | Vendored nlohmann/json |
| `LICENSE` | MIT |

## Output Example

```json
{"Num":0,"TextLength":120,"MsgSeqNum":12345,"SendingTime":"2024-01-01 09:30:00.123456","MsgSize":60,"BlockLength":32,"TemplateID":46,"SchemaID":1,"Version":9,"MessageType":"MDIncrementalRefreshBook46","TransactTime":"2024-01-01 09:30:00.123456","EndOfEvent":true,"NoMDEntries":1,"MDEntries":[{"MDEntryPx":4750.25,"MDEntrySize":10,"SecurityID":123456,"RptSeq":100,"NumberOfOrders":2,"MDPriceLevel":1,"MDUpdateAction":"New","MDEntryType":"Bid","TradeableSize":10}],"NoOrderIDEntries":0,"OrderIDEntries":[]}
```

Order-book snapshots (`order_book.json`) look like:

```json
{"Num":0,"MsgSeqNum":12345,"SendingTime":"2024-01-01 09:30:00.123456","TransactTime":"2024-01-01 09:30:00.123456","SecurityID":123456,"Bids":[{"Level":1,"MDEntryPx":4750.25,"MDEntrySize":10,"NumberOfOrders":2,"TradeableSize":10}],"Offers":[]}
```

Incremental actions: `New`, `Change`/`Overlay`, `Delete`, `DeleteThru`, `DeleteFrom`, `BookReset`.

With `--snapshot`, the first lines of `order_book.json` are the published book.
`MsgSeqNum` on those lines is `LastMsgSeqNumProcessed` from the snapshot, so it
lines up with the incremental feed.

## Working With The Data

```sh
jq -r '.MessageType' decoded.json | sort | uniq -c | sort -nr
jq 'select(.TemplateID == 46)' decoded.json | head
```

```python
import pandas as pd
df = pd.read_json("decoded.json", lines=True)
print(df["MessageType"].value_counts())
```

## Development Notes

1. Find the layout in `templates_FixBinary.xml`.
2. Declare/implement the decoder in `decode_functions.hpp` / `.cpp`.
3. Add a `case` in `decode_packet` (`CME_Decoding.cpp`).
4. `make`

## Assumptions & Limitations

- Ethernet + IPv4 + UDP only (no VLAN/IPv6/TCP recovery).
- Little-endian numerics; prices scaled by `1e9`; CME nulls → JSON `null`.
- Timestamps use the local timezone.
- Default output paths are `decoded.json` and `order_book.json` (`-o` / `-b` to change them).
- Minimal bounds checking — use trusted captures.
- Without `--snapshot`, the book is built only from template `46` deltas. A capture that starts mid-session does not contain the earlier levels those deltas refer to.
- The book is the published market-by-price ladder, not market-by-order (`47` / `SAMBO`). Each side is kept to the published depth (3 on this FX options channel, raised if a deeper `MDPriceLevel` arrives). A new level that shifts the book drops the price past that depth. A price already on that side is replaced, not inserted again.
