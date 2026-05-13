#pragma once

#include <bit>
#include <cstdint>

namespace ouch {

static_assert(std::endian::native == std::endian::little,
              "ouch wire encoders assume a little-endian host");

inline uint16_t hton16(uint16_t v) noexcept { return __builtin_bswap16(v); }
inline uint32_t hton32(uint32_t v) noexcept { return __builtin_bswap32(v); }
inline uint64_t hton64(uint64_t v) noexcept { return __builtin_bswap64(v); }
inline uint16_t ntoh16(uint16_t v) noexcept { return hton16(v); }
inline uint32_t ntoh32(uint32_t v) noexcept { return hton32(v); }
inline uint64_t ntoh64(uint64_t v) noexcept { return hton64(v); }

enum class Side : char {
    Buy             = 'B',
    Sell            = 'S',
    SellShort       = 'T',
    SellShortExempt = 'E',
};

enum class Display : char {
    Attributable = 'Y',
    Anonymous    = 'N',
};

enum class Capacity : char {
    Agency            = 'A',
    Principal         = 'P',
    RisklessPrincipal = 'R',
    Other             = 'O',
};

enum class ISE : char {
    Eligible    = 'Y',
    NotEligible = 'N',
};

enum class CrossType : char {
    Continuous   = 'N',
    Opening      = 'O',
    Closing      = 'C',
    HaltIPO      = 'H',
    Supplemental = 'S',
    Retail       = 'R',
};

enum class CustomerType : char {
    Retail    = 'R',
    NotRetail = 'N',
    Default   = ' ',
};

enum class OrderState : char {
    Live = 'L',
    Dead = 'D',
};

enum class BBOWeight : char {
    ZeroTo0_2  = '0',
    Point2To1  = '1',
    OneTo2     = '2',
    Above2     = '3',
    Unspecified= ' ',
};

enum class CancelReason : char {
    UserRequested = 'U',
    IOCTimeout    = 'I',
    Timeout       = 'T',
    Supervisory   = 'S',
    Regulatory    = 'D',
    SelfMatch     = 'Q',
};

enum class RejectReason : char {
    QuoteUnavailable        = 'Q',
    DestinationHalted       = 'H',
    InvalidDisplay          = 'D',
    InvalidMaxFloor         = 'F',
    InvalidPegType          = 'P',
    FatFinger               = 'X',
    TooLateToCancel         = 'L',
    InvalidOddLotTolerance  = 'T',
    InvalidSymbol           = 'S',
    InvalidPrice            = 'Z',
};

enum class Liquidity : char {
    Added         = 'A',
    Removed       = 'R',
    OpeningCross  = 'O',
    ClosingCross  = 'C',
    HaltCross     = 'H',
    Supplemental  = 'S',
};

enum class EventCode : char {
    StartOfMessages  = 'O',
    StartSystemHours = 'S',
    StartMarketHours = 'Q',
    EndMarketHours   = 'M',
    EndSystemHours   = 'E',
    EndOfMessages    = 'C',
};

namespace price {
    constexpr uint32_t MARKET = 0x7FFFFFFFu;  // signed-int max
}

namespace tif {
    constexpr uint32_t IOC          = 0;
    constexpr uint32_t MARKET_HOURS = 99998;
    constexpr uint32_t SYSTEM_HOURS = 99999;
}


#pragma pack(push, 1)

// Client -> Server

struct EnterOrder {
    static constexpr char TYPE = 'O';
    char         msg_type;                       // 'O'
    char         order_token[14];                // ASCII, left-justified, space-padded
    Side         side;
    uint32_t     shares;
    char         stock[8];                       // space-padded uppercase
    uint32_t     price;                          // price * 10000; price::MARKET = market
    uint32_t     time_in_force;
    char         firm[4];
    Display      display;
    Capacity     capacity;
    ISE          intermarket_sweep_eligibility;
    uint32_t     minimum_quantity;
    CrossType    cross_type;
    CustomerType customer_type;
};
static_assert(sizeof(EnterOrder) == 49, "EnterOrder wire size must be 49 bytes");

struct CancelOrder {
    static constexpr char TYPE = 'X';
    char     msg_type;                           // 'X'
    char     order_token[14];
    uint32_t shares;                             // intended shares; 0 = cancel remaining
};
static_assert(sizeof(CancelOrder) == 19, "CancelOrder wire size must be 19 bytes");

struct ReplaceOrder {
    static constexpr char TYPE = 'U';
    char     msg_type;                           // 'U'
    char     existing_order_token[14];
    char     replacement_order_token[14];
    uint32_t shares;
    uint32_t price;
    uint32_t time_in_force;
    Display  display;
    ISE      intermarket_sweep_eligibility;
    uint32_t minimum_quantity;
};
static_assert(sizeof(ReplaceOrder) == 47, "ReplaceOrder wire size must be 47 bytes");

// Server -> Client

struct SystemEvent {
    static constexpr char TYPE = 'S';
    char      msg_type;                          // 'S'
    uint64_t  timestamp;                         // ns since midnight
    EventCode event_code;
};
static_assert(sizeof(SystemEvent) == 10, "SystemEvent wire size must be 10 bytes");

struct OrderAccepted {
    static constexpr char TYPE = 'A';
    char       msg_type;                         // 'A'
    uint64_t   timestamp;
    char       order_token[14];
    Side       side;
    uint32_t   shares;
    char       stock[8];
    uint32_t   price;
    uint32_t   time_in_force;
    char       firm[4];
    Display    display;
    uint64_t   order_reference_number;           // exchange-assigned, used on ITCH
    Capacity   capacity;
    ISE        intermarket_sweep_eligibility;
    uint32_t   minimum_quantity;
    CrossType  cross_type;
    OrderState order_state;
    BBOWeight  bbo_weight_indicator;
};
static_assert(sizeof(OrderAccepted) == 66, "OrderAccepted wire size must be 66 bytes");

struct OrderReplaced {
    static constexpr char TYPE = 'U';
    char       msg_type;                         // 'U'
    uint64_t   timestamp;
    char       replacement_order_token[14];
    Side       side;
    uint32_t   shares;
    char       stock[8];
    uint32_t   price;
    uint32_t   time_in_force;
    char       firm[4];
    Display    display;
    uint64_t   order_reference_number;
    Capacity   capacity;
    ISE        intermarket_sweep_eligibility;
    uint32_t   minimum_quantity;
    CrossType  cross_type;
    OrderState order_state;
    char       previous_order_token[14];
    BBOWeight  bbo_weight_indicator;
};
static_assert(sizeof(OrderReplaced) == 80, "OrderReplaced wire size must be 80 bytes");

struct OrderExecuted {
    static constexpr char TYPE = 'E';
    char      msg_type;                          // 'E'
    uint64_t  timestamp;
    char      order_token[14];
    uint32_t  executed_shares;
    uint32_t  execution_price;
    Liquidity liquidity_flag;
    uint64_t  match_number;                      // unique fill id, monotonic
};
static_assert(sizeof(OrderExecuted) == 40, "OrderExecuted wire size must be 40 bytes");

struct OrderCanceled {
    static constexpr char TYPE = 'C';
    char         msg_type;                       // 'C'
    uint64_t     timestamp;
    char         order_token[14];
    uint32_t     decrement_shares;
    CancelReason reason;
};
static_assert(sizeof(OrderCanceled) == 28, "OrderCanceled wire size must be 28 bytes");

struct OrderRejected {
    static constexpr char TYPE = 'J';
    char         msg_type;                       // 'J'
    uint64_t     timestamp;
    char         order_token[14];
    RejectReason reason;
};
static_assert(sizeof(OrderRejected) == 24, "OrderRejected wire size must be 24 bytes");

#pragma pack(pop)

inline void encode(EnterOrder& m) noexcept {
    m.shares           = hton32(m.shares);
    m.price            = hton32(m.price);
    m.time_in_force    = hton32(m.time_in_force);
    m.minimum_quantity = hton32(m.minimum_quantity);
}

inline void encode(CancelOrder& m) noexcept {
    m.shares = hton32(m.shares);
}

inline void encode(ReplaceOrder& m) noexcept {
    m.shares           = hton32(m.shares);
    m.price            = hton32(m.price);
    m.time_in_force    = hton32(m.time_in_force);
    m.minimum_quantity = hton32(m.minimum_quantity);
}

inline void encode(SystemEvent& m) noexcept {
    m.timestamp = hton64(m.timestamp);
}

inline void encode(OrderAccepted& m) noexcept {
    m.timestamp              = hton64(m.timestamp);
    m.shares                 = hton32(m.shares);
    m.price                  = hton32(m.price);
    m.time_in_force          = hton32(m.time_in_force);
    m.order_reference_number = hton64(m.order_reference_number);
    m.minimum_quantity       = hton32(m.minimum_quantity);
}

inline void encode(OrderReplaced& m) noexcept {
    m.timestamp              = hton64(m.timestamp);
    m.shares                 = hton32(m.shares);
    m.price                  = hton32(m.price);
    m.time_in_force          = hton32(m.time_in_force);
    m.order_reference_number = hton64(m.order_reference_number);
    m.minimum_quantity       = hton32(m.minimum_quantity);
}

inline void encode(OrderExecuted& m) noexcept {
    m.timestamp       = hton64(m.timestamp);
    m.executed_shares = hton32(m.executed_shares);
    m.execution_price = hton32(m.execution_price);
    m.match_number    = hton64(m.match_number);
}

inline void encode(OrderCanceled& m) noexcept {
    m.timestamp        = hton64(m.timestamp);
    m.decrement_shares = hton32(m.decrement_shares);
}

inline void encode(OrderRejected& m) noexcept {
    m.timestamp = hton64(m.timestamp);
}

template <typename T>
inline void decode(T& m) noexcept { encode(m); }

}
