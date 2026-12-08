#pragma once

#include <vector>
#include "Types.h"

namespace exchange::core{

constexpr int32_t PRICE_LEVEL = 65536;
constexpr int32_t NO_ASK = 65536;
constexpr int32_t NO_BID = -1;
constexpr Price MAX_PRICE = PRICE_LEVEL - 1;
constexpr Price MIN_PRICE = 0;

struct Book{

  std::vector<Level> asks;
  std::vector<Level> bids;
  int32_t best_ask;
  int32_t best_bid;

  Book()
    :asks(PRICE_LEVEL) , bids(PRICE_LEVEL),
     best_ask(NO_ASK) , best_bid(NO_BID) {}
};

}
