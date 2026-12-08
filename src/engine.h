#pragma once

#include "order_table.h"
#include "book.h"


namespace exchange::core{

struct engine{

  OrderTable orders;
  Book book;

  engine(std::size_t capacity) : orders(capacity){}

  void advance_best_ask(){

    int32_t p = book.best_ask + 1;

    while(p < PRICE_LEVEL && book.asks[p].head == NONE){
      p++;
    }

    book.best_ask = p;
  }

  void retreat_best_bid(){

    int32_t p = book.best_bid - 1;

    while(p >= 0 && book.bids[p].head == NONE){
      p--;
    }

    book.best_bid = p;
  }

  void cancel(OrderId id){

    if(id >= orders.table.size()){
      return;
    }

    Order& o = orders.table[id];

    if(o.live == 0){
      return;
    }

    if(o.side == 1){

      Level& level = book.asks[o.price];

      orders.remove(level , id);

      if(level.head == NONE && book.best_ask == o.price){
        advance_best_ask();
      }
    }

    else{

      Level& level = book.bids[o.price];

      orders.remove(level , id);

      if(level.head == NONE && book.best_bid == o.price){
        retreat_best_bid();
      }
    }
  }
};

}
