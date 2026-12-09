#pragma once

#include "Order_Table.h"
#include "Book.h"


namespace exchange::core{

struct Engine{

  OrderTable orders;
  Book book;
  std::vector<Trade> trades;

  Engine(std::size_t capacity) : orders(capacity){}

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

    Slot slot = id_slot(id);

    if(slot >= orders.table.size()){
      return;
    }

    if(orders.generation[slot] != id_generation(id)){
      return;
    }

    Order& o = orders.table[slot];

    if(o.live == 0){
      return;
    }

    if(o.side == 1){

      Level& level = book.asks[o.price];

      orders.remove(level , slot);

      if(level.head == NONE && book.best_ask == o.price){
        advance_best_ask();
      }
    }
    else{

      Level& level = book.bids[o.price];

      orders.remove(level , slot);

      if(level.head == NONE && book.best_bid == o.price){
        retreat_best_bid();
      }
    }
  }

  Qty match_buy(OrderId id , Price price , Qty qty){

    while(qty > 0 && book.best_ask <= price){

      Level& level = book.asks[book.best_ask];
      OrderId head = level.head;
      Order& resting = orders.table[head];

      Qty traded = std::min(qty , resting.qty);
      qty -= traded;
      resting.qty -= traded;

      trades.push_back({resting.price , traded , id , orders.id_of(head)});

      if(resting.qty == 0){
        orders.remove(level , head);

        if(level.head == NONE){
          advance_best_ask();
        }
      }
    }

    return qty;
  }

  Qty match_sell(OrderId id , Price price , Qty qty){

    while(qty > 0 && book.best_bid >= price){

      Level& level = book.bids[book.best_bid];
      OrderId head = level.head;
      Order& resting = orders.table[head];

      Qty traded = std::min(qty , resting.qty);
      qty -= traded;
      resting.qty -= traded;

      trades.push_back({resting.price , traded , orders.id_of(head) , id});

      if(resting.qty == 0){
        orders.remove(level , head);

        if(level.head == NONE){
          retreat_best_bid();
        }
      }
    }

    return qty;
  }

  OrderId submit_buy(Price price , Qty qty){

    Slot slot = orders.allocate();
    if(slot == NONE){
      return NO_ORDER;
    }

    OrderId id = orders.id_of(slot);

    qty = match_buy(id,price,qty);

    if(qty == 0){

      orders.free_slot(slot);
      return id;
    }

    Order& o = orders.table[slot];
    o.price = price;
    o.side = 0;
    o.qty = qty;
    orders.push_back(book.bids[price] , slot);

    if(price > book.best_bid){
      book.best_bid = price;
    }

    return id;
  }

  OrderId submit_sell(Price price , Qty qty){

    Slot slot = orders.allocate();
    if(slot == NONE){
      return NO_ORDER;
    }

    OrderId id = orders.id_of(slot);

    qty = match_sell(id,price,qty);

    if(qty == 0){

      orders.free_slot(slot);
      return id;
    }

    Order& o = orders.table[slot];
    o.side = 1;
    o.price = price;
    o.qty = qty;
    orders.push_back(book.asks[price] , slot);

    if(price < book.best_ask){
      book.best_ask = price;
    }

    return id;
  };

  OrderId market_buy(Qty qty){

    Slot slot = orders.allocate();
    if(slot == NONE){
      return NO_ORDER;
    }

    OrderId id = orders.id_of(slot);
    match_buy(id,MAX_PRICE,qty);

    orders.free_slot(slot);
    return id;
  }

  OrderId market_sell(Qty qty){

    Slot slot = orders.allocate();
    if(slot == NONE){
      return NO_ORDER;
    }

    OrderId id = orders.id_of(slot);
    match_sell(id,MIN_PRICE,qty);

    orders.free_slot(id);
    return id;
  }
};

}
