#pragma once

#include <cstdint>

namespace exchange::core {

using Price = std::uint16_t;
using Qty = std::int32_t;
using OrderId = std::uint32_t;

constexpr OrderId NONE = 0xFFFFFFFF;

struct Order{

  Price price;
  uint8_t side; //1 == ask & 0 == bid
  uint8_t live;
  Qty qty;
  OrderId prev;
  OrderId next;
};

static_assert(sizeof(Order) == 16);
static_assert(64 % sizeof(Order) == 0);

struct Level{

  OrderId head = NONE;
  OrderId tail = NONE;
};

static_assert(sizeof(Level) == 8);

struct Trade{

  Price price;
  Qty qty;
  OrderId buy_id;
  OrderId sell_id;
};

static_assert(sizeof(Trade) == 16);
}
