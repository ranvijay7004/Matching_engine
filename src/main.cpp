#include "Engine.h"
#include <iostream>

using namespace exchange::core;

int main(){
   
  Engine e(8);

  OrderId buy = e.submit_buy(100,6);
  OrderId sell = e.submit_sell(99 , 5);
  std::cout<<buy<<"\n";
  std::cout<<sell<<"\n";
  std::cout<<buy;
}

