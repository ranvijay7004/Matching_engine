#pragma once

#include <cassert>
#include <cstddef>
#include <vector>

#include "Types.h"

namespace exchange::core{

struct OrderTable{

  std::vector<Order> table;
  OrderId free_head;

  OrderTable(std::size_t capacity)
   :table(capacity) , free_head(0){

    assert(capacity > 0);
    
    for(std::size_t i = 0 ; i + 1 < capacity ; i++){

      table[i].next = static_cast<OrderId>(i+1);
    }

    table[capacity -1].next = NONE;
  }

  OrderId allocate(){

    if(free_head == NONE){
      return NONE;
    }

    OrderId id = free_head;
    free_head = table[id].next;

    return id;
  }

  void free_slot(OrderId id){

    table[id].next = free_head;
    free_head = id;
  }

  void push_back(Level& level , OrderId id){
    
    table[id].live = 1;
    table[id].next = NONE;
    table[id].prev = level.tail;

    if(level.tail == NONE){
      level.head = id;
    }
    else{
      table[level.tail].next = id;
    }

    level.tail = id;
  }

  void unlink(Level& level , OrderId id){

    OrderId after = table[id].next;
    OrderId before = table[id].prev;

    if(before == NONE){
      level.head = after;
    }
    else{
      table[before].next = after;
    }

    if(after == NONE){
      level.tail = before;
    }
    else{
      table[after].prev = before;
    }
  }

  void remove(Level& level , OrderId id){

    table[id].live = 0;
    unlink(level , id);
    free_slot(id);
  }
};

}

