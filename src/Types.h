#pragma once

#include <cstdint>

namespace exchange::core {

using Price = std::uint16_t;
using Qty = std::int32_t;
using Slot = std::uint32_t;
using OrderId = std::uint64_t;

constexpr Slot NONE = 0xFFFFFFFF;
constexpr OrderId NO_ORDER = ~OrderId(0);

constexpr OrderId make_id(Slot slot , std::uint32_t generation){
  return (OrderId(generation) << 32) | slot;
}

constexpr Slot id_slot(OrderId id){
  return (static_cast<Slot>(id & 0xFFFFFFFF));
}

constexpr std::uint32_t id_generation(OrderId id){
  return (static_cast<uint32_t>(id >> 32));
}


static_assert(id_slot(make_id(9,3)) == 9);
static_assert(id_generation(make_id(9,2)) == 2);

static_assert(id_slot(make_id(0xFFFFFFFF , 0xFFFFFFFF))
== 0xFFFFFFFF);

static_assert(id_generation(make_id(0xFFFFFFFF , 0xFFFFFFFF))
== 0xFFFFFFFF);


struct Order{

  Price price;
  uint8_t side; //1 == ask & 0 == bid
  uint8_t live;
  Qty qty;
  Slot prev;
  Slot next;
};

static_assert(sizeof(Order) == 16);
static_assert(64 % sizeof(Order) == 0);

struct Level{

  Slot head = NONE;
  Slot tail = NONE;
};

static_assert(sizeof(Level) == 8);

struct Trade{

  Price price;
  Qty qty;
  OrderId buy_id;
  OrderId sell_id;
};

static_assert(sizeof(Trade) == 24);
}
