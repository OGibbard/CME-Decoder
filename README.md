# CME Decoder

A small CME MDP 3.0 / Simple Binary Encoding decoder for offline packet captures.

The main implementation is the C++ decoder in `CME_Decoding.cpp`. It reads an
Ethernet/IP/UDP PCAP file with `libpcap`, strips the network headers, decodes
the CME packet and message headers, and writes one JSON object per decoded UDP
payload to `output_dpkt_cpp.json`.

The Python files are kept as readable prototype/reference implementations. The
C++ path is the faster and more complete command-line workflow.

## What It Decodes

Every decoded row includes the packet-level fields:

- `Num`
- `TextLength`
- `MsgSeqNum`
- `SendingTime`
- `MsgSize`
- `BlockLength`
- `TemplateID`
- `SchemaID`
- `Version`
- `MessageType`

The decoder currently extracts detailed fields for these incremental market data
templates:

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

The dispatcher also recognises template IDs `4`, `12`, `15`, `16`, `39`, and
`52` through `69`, but most of those are currently labelled only by
`MessageType` and do not yet have full field-level decoders.

## Repository Layout

| File | Purpose |
| --- | --- |
| `CME_Decoding.cpp` | C++ entry point. Opens a PCAP, extracts UDP payloads, dispatches by CME template ID, and writes JSONL output. |
| `decode_functions.cpp` / `decode_functions.hpp` | Field decoders for supported CME templates. |
| `useful.cpp` / `useful.hpp` | Shared lookup tables and timestamp formatting helpers. |
| `templates_FixBinary.xml` | CME SBE template reference used while building the decoders. |
| `Makefile` | Builds the C++ executable. Downloads `json.hpp` if it is missing. |
| `CME_Decoding.py` | Original PyShark-based prototype. |
| `CME_Decoding_dpkt.py` | `dpkt`-based Python prototype. |
| `order_book.cpp` / `order_book.hpp` | C++ market-by-price order book for template `46` updates. |
| `order_book.py` | Python market-by-price order book for template `46` updates. |
| `decode_functions.py`, `useful.py` | Python reference decoders and helpers. |
| `json.hpp` | Vendored `nlohmann/json` single-header dependency. |
| `config.py` | Python PCAP path (`crude_file`). Edit before running the prototypes. |
| `LICENSE` | MIT license. |

## Requirements

### C++ Decoder

- A C++17 compiler, such as `g++` or `clang++`
- `make`
- `libpcap`
- `curl`, only needed if `json.hpp` has to be downloaded by the Makefile

On macOS:

```sh
brew install libpcap
make
```

On Debian/Ubuntu:

```sh
sudo apt-get update
sudo apt-get install build-essential libpcap-dev curl
make
```

### Python Prototypes

The Python scripts are optional. Edit `config.py` so `crude_file` points at
your PCAP capture before running them.

Typical dependencies:

```sh
python3 -m pip install dpkt pyshark tqdm pytz numpy
```

`pyshark` also requires a working Wireshark/TShark installation.

Run the `dpkt` prototype:

```sh
python3 CME_Decoding_dpkt.py
```

It writes decoded messages to `output_dpkt.json` and book snapshots to
`order_book_python_dpkt.json`.

Run the PyShark prototype:

```sh
python3 CME_Decoding.py
```

It writes decoded messages to `output.json` and book snapshots to
`order_book_python.json`.

## Build

Build the C++ executable:

```sh
make
```

This produces:

```text
cme_decoder
```

Clean build artifacts:

```sh
make clean
```

## Usage

Run the decoder against an offline PCAP:

```sh
./cme_decoder path/to/input.pcap
```

Limit the number of decoded packets:

```sh
./cme_decoder path/to/input.pcap 100000
```

The executable writes newline-delimited JSON to:

```text
output_dpkt_cpp.json
```

It also maintains a market-by-price order book from template `46`
(`MDIncrementalRefreshBook46`) updates and writes top-of-book snapshots to:

```text
order_book_cpp.json
```

It also prints progress every 10,000 processed UDP packets.

## Output Example

Each line is one decoded payload:

```json
{"Num":0,"TextLength":120,"MsgSeqNum":12345,"SendingTime":"2024-01-01 09:30:00.123456","MsgSize":60,"BlockLength":32,"TemplateID":46,"SchemaID":1,"Version":9,"MessageType":"MDIncrementalRefreshBook46","TransactTime":"2024-01-01 09:30:00.123456","EndOfEvent":true,"NoMDEntries":1,"MDEntries":[{"MDEntryPx":4750.25,"MDEntrySize":10,"SecurityID":123456,"RptSeq":100,"NumberOfOrders":2,"MDPriceLevel":1,"MDUpdateAction":"New","MDEntryType":"Bid","TradeableSize":10}],"NoOrderIDEntries":0,"OrderIDEntries":[]}
```

The exact fields depend on `TemplateID`. Repeating groups are emitted as JSON
arrays such as `MDEntries`, `Entries`, and `OrderIDEntries`.

## Order Book Output

`order_book_cpp.json` contains one snapshot for each `SecurityID` touched by a
template `46` packet. Each snapshot includes the source packet metadata and the
current bid/offer levels known to the decoder:

```json
{"Num":0,"MsgSeqNum":12345,"SendingTime":"2024-01-01 09:30:00.123456","TransactTime":"2024-01-01 09:30:00.123456","SecurityID":123456,"Bids":[{"Level":1,"MDEntryPx":4750.25,"MDEntrySize":10,"NumberOfOrders":2,"TradeableSize":10}],"Offers":[]}
```

The book applies CME level actions as follows:

- `New` inserts a level and shifts worse levels away from the touch.
- `Change` and `Overlay` replace the specified level.
- `Delete` removes one level and shifts worse levels toward the touch.
- `DeleteThru` removes levels from the touch through the specified level.
- `DeleteFrom` removes the specified level and all worse levels.
- `BookReset` clears both sides for that `SecurityID`.

The Python order book uses the same snapshot shape. The dpkt script writes
`order_book_python_dpkt.json`; the PyShark script writes
`order_book_python.json`.

## Assumptions

- Input captures are Ethernet frames containing IPv4 UDP packets.
- The UDP payload begins with the CME MDP packet header followed by a single
  message header/body in the format currently handled by the decoder.
- Numeric fields are little-endian.
- Price mantissas are scaled by `1_000_000_000`.
- CME null sentinel values are emitted as JSON `null`.
- C++ timestamps are formatted using the machine's local timezone.

## Working With The Data

Because the output is JSONL, it works well with tools such as `jq`, Python,
DuckDB, or pandas.

Show message type counts:

```sh
jq -r '.MessageType' output_dpkt_cpp.json | sort | uniq -c | sort -nr
```

Inspect one template:

```sh
jq 'select(.TemplateID == 46)' output_dpkt_cpp.json | head
```

Load in Python:

```python
import pandas as pd

df = pd.read_json("output_dpkt_cpp.json", lines=True)
print(df["MessageType"].value_counts())
```

Load order book snapshots:

```python
books = pd.read_json("order_book_cpp.json", lines=True)
print(books[["MsgSeqNum", "SecurityID", "Bids", "Offers"]].tail())
```

## Development Notes

To add support for another template:

1. Find the template layout in `templates_FixBinary.xml`.
2. Add a decoder function declaration to `decode_functions.hpp`.
3. Implement the decoder in `decode_functions.cpp`.
4. Add a `case` in `decode_packet` in `CME_Decoding.cpp`.
5. Rebuild with `make`.

Keep the JSON field names close to the CME field names. That makes the output
easy to compare with the SBE template and with packet captures in Wireshark.

## Current Limitations

- The C++ decoder always writes to `output_dpkt_cpp.json`; the output path is
  not currently configurable from the command line.
- Some recognised templates are not fully decoded yet.
- The parser assumes a straightforward Ethernet/IP/UDP PCAP structure and does
  not currently handle VLAN tags, IPv6, TCP recovery streams, or non-Ethernet
  link types.
- Bounds checking inside individual template decoders is minimal. Use trusted
  captures or add validation before decoding malformed/untrusted data.
- The order book currently uses market-by-price template `46` updates. It does
  not yet build market-by-order state from template `47`.
