#include "engine.h"

using namespace exchange::core;

int main(){
   
  engine e(8);

  OrderId a = e.orders.allocate();
  e.orders.table[a].side = 1;
  e.orders.table[a].price = 101;
  e.orders.push_back(e.book.asks[101] , a);

  OrderId b  = e.orders.allocate();
  e.orders.table[b].side = 1;
  e.orders.table[b].price = 102;
  e.orders.push_back(e.book.asks[102] , b);

  e.book.best_ask = 101;

  e.cancel(a);

  assert(e.book.best_ask == 102);
  assert(e.orders.table[a].live == 0);

  e.cancel(b);

  assert(e.book.best_ask == 65536);
  
  e.cancel(b);
}

