#pragma once

#include <cassert>
#include <cstddef>
#include <vector>

#include "Types.h"

namespace exchange::core{

struct OrderTable{

  std::vector<Order> table;
  std::vector<std::uint32_t> generation;
  Slot free_head;

  OrderTable(std::size_t capacity)
   :table(capacity) , generation(capacity , 0) , free_head(0){

    assert(capacity > 0);
    
    for(std::size_t i = 0 ; i + 1 < capacity ; i++){

      table[i].next = static_cast<Slot>(i+1);
    }

    table[capacity -1].next = NONE;
  }

  Slot allocate(){

    if(free_head == NONE){
      return NONE;
    }

    Slot slot = free_head;
    free_head = table[slot].next;

    return slot;
  }

  void free_slot(Slot slot){

    generation[slot]++;
    table[slot].next = free_head;
    free_head = slot;
  }

  OrderId id_of(Slot slot) const{
    return make_id(slot , generation[slot]);
  }

  void push_back(Level& level , Slot slot){
    
    table[slot].live = 1;
    table[slot].next = NONE;
    table[slot].prev = level.tail;

    if(level.tail == NONE){
      level.head = slot;
    }
    else{
      table[level.tail].next = slot;
    }

    level.tail = slot;
  }

  void unlink(Level& level , Slot slot){

    Slot after = table[slot].next;
    Slot before = table[slot].prev;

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

  void remove(Level& level , Slot slot){

    table[slot].live = 0;
    unlink(level , slot);
    free_slot(slot);
  }
};

}

