#include "useful.hpp"

const std::map<int, std::string> match_event_indicator = {
    {0, "LastTradeMsg"},
    {1, "LastVolumeMsg"},
    {2, "LastQuoteMsg"},
    {3, "LastStatsMsg"},
    {4, "LastImpliedMsg"},
    {5, "RecoveryMsg"},
    {6, "Reserved"},
    {7, "EndOfEvent"}
};

const std::map<int, std::string> MDUpdateAction = {
    {0, "New"},
    {1, "Change"},
    {2, "Delete"},
    {3, "DeleteThru"},
    {4, "DeleteFrom"},
    {5, "Overlay"}
};

const std::map<char, std::string> MDEntryTypeBook = {
    {'0', "Bid"}, 
    {'1', "Offer"}, 
    {'E', "ImpliedBid"}, 
    {'F', "ImpliedOffer"}, 
    {'J', "BookReset"},
    {'w', "MarketBestOffer"},
    {'x', "MarketBestBid"}
};

const std::map<int, std::string> OrderUpdateAction = {
    {0, "New"},
    {1, "Update"},
    {2, "Delete"}
};

const std::map<char, std::string> MDEntryType = {
    {'0', "Bid"},
    {'1', "Offer"},
    {'2', "Trade"},
    {'4', "OpenPrice"},
    {'6', "SettlementPrice"},
    {'7', "TradingSessionHighPrice"},
    {'8', "TradingSessionLowPrice"},
    {'9', "VWAP"},
    {'B', "ClearedVolume"},
    {'C', "OpenInterest"},
    {'E', "ImpliedBid"},
    {'F', "ImpliedOffer"},
    {'J', "BookReset"},
    {'N', "SessionHighBid"},
    {'O', "SessionLowOffer"},
    {'W', "FixingPrice"},
    {'e', "ElectronicVolume"},
    {'g', "ThresholdLimitsandPriceBandVariation"},
    {'w', "MarketBestOffer"},
    {'x', "MarketBestBid"}
};

const std::map<int, std::pair<std::string, std::string>> SettlPriceType = {
    {0, {"Final", "Preliminary"}},
    {1, {"Actual", "Theoretical"}},
    {2, {"SettlementAtTradingTick", "SettlementAtClearingTick"}},
    {3, {"Intraday", "Undefined"}},
    {7, {"NotNull", "IsNull"}}
};

const std::map<int, std::string> OpenCloseSettlFlag = {
    {0, "DailyOpenPrice"},
    {5, "IndicativeOpeningPrice"},
    {100, "IntradayVWAP"},
    {101, "RepoAverage8_30AM"},
    {102, "RepoAverage10AM"},
    {103, "PrevSessionRepoAverage10AM"}
};

const std::map<int, std::string> AggressorSide = {
    {0, "No Aggressor"},
    {1, "Buy"},
    {2, "Sell"}
};
