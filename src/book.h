#pragma once

#include <vector>
#include "types.h"

namespace exchange::core{

  constexpr std::size_t PRICE_LEVEL = 65536;
  constexpr int32_t NO_ASK = 65536;
  constexpr int32_t NO_BID = -1;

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
