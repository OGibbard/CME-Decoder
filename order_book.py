from dataclasses import dataclass
from typing import Dict, List, Set


@dataclass
class PriceLevel:
    price: float = 0.0
    size: int = 0
    number_of_orders: int = 0
    tradeable_size: int = 0

    def to_dict(self, level: int) -> dict:
        return {
            "Level": level,
            "MDEntryPx": self.price,
            "MDEntrySize": self.size,
            "NumberOfOrders": self.number_of_orders,
            "TradeableSize": self.tradeable_size,
        }


class OrderBook:
    def __init__(self):
        self.books: Dict[int, Dict[str, List[PriceLevel]]] = {}

    def apply(self, message: dict) -> Set[int]:
        changed = set()
        if message.get("TemplateID") != 46 or not isinstance(message.get("MDEntries"), list):
            return changed

        for entry in message["MDEntries"]:
            security_id = entry.get("SecurityID")
            entry_type = entry.get("MDEntryType")
            if security_id is None or entry_type is None:
                continue

            book = self.books.setdefault(security_id, {"Bids": [], "Offers": []})
            changed.add(security_id)

            if entry_type == "BookReset":
                book["Bids"].clear()
                book["Offers"].clear()
                continue

            side_name = self._side_name(entry_type)
            price_level = entry.get("MDPriceLevel")
            if side_name is None or price_level is None:
                continue

            self._apply_level_update(
                book[side_name],
                entry.get("MDUpdateAction", "Unknown"),
                int(price_level),
                self._level_from_entry(entry),
            )

        return changed

    def snapshot(self, security_id: int, source: dict, depth: int = 10) -> dict:
        book = self.books.get(security_id, {"Bids": [], "Offers": []})
        return {
            "Num": source.get("Num", 0),
            "MsgSeqNum": source.get("MsgSeqNum", 0),
            "SendingTime": source.get("SendingTime", ""),
            "TransactTime": source.get("TransactTime", ""),
            "SecurityID": security_id,
            "Bids": self._side_to_json(book["Bids"], depth),
            "Offers": self._side_to_json(book["Offers"], depth),
        }

    @staticmethod
    def _side_name(entry_type: str):
        if entry_type in {"Bid", "ImpliedBid", "MarketBestBid"}:
            return "Bids"
        if entry_type in {"Offer", "ImpliedOffer", "MarketBestOffer"}:
            return "Offers"
        return None

    @staticmethod
    def _level_from_entry(entry: dict) -> PriceLevel:
        return PriceLevel(
            price=entry.get("MDEntryPx") or 0.0,
            size=entry.get("MDEntrySize") or 0,
            number_of_orders=entry.get("NumberOfOrders") or 0,
            tradeable_size=entry.get("TradeableSize") or 0,
        )

    @staticmethod
    def _side_to_json(side: List[PriceLevel], depth: int) -> List[dict]:
        return [level.to_dict(i + 1) for i, level in enumerate(side[:depth])]

    @staticmethod
    def _apply_level_update(side: List[PriceLevel], action: str, level: int, price_level: PriceLevel):
        if level <= 0:
            return

        index = level - 1

        if action == "New":
            side.insert(min(index, len(side)), price_level)
        elif action in {"Change", "Overlay"}:
            while len(side) <= index:
                side.append(PriceLevel())
            side[index] = price_level
        elif action == "Delete":
            if index < len(side):
                side.pop(index)
        elif action == "DeleteThru":
            del side[:level]
        elif action == "DeleteFrom":
            del side[index:]
