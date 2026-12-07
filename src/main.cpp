#include "types.h"
#include "order_table.h"

using namespace exchange::core;

int main(){

  OrderTable t(8);
  std::vector<Level> level(200);

  OrderId a = t.allocate();
  t.table[a].price = 100;
  t.push_back(level[100] , a);

  OrderId b = t.allocate();
  t.table[b].price = 100;
  t.push_back(level[100] , b);

  OrderId c = t.allocate();
  t.table[c].price = 100;
  t.push_back(level[100] , c);
 
  t.remove(level[100] , b);

  assert(t.table[0].next == 2);
  assert(level[100].tail == 2);
  assert(level[100].head == 0);

  t.remove(level[100] , a);

  assert(level[100].tail == 2);
  assert(level[100].head == 2);

  t.remove(level[100] , c);

  assert(level[100].head == NONE);
  assert(level[100].tail == NONE);

}
