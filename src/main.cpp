#include "Engine.h"
#include <iostream>

using namespace exchange::core;

int main(){
   
  Engine e(8);

  Slot buy = e.submit_buy(100,6);
  Slot sell = e.submit_sell(99 , 5);
  std::cout<<buy<<"\n";
  std::cout<<sell<<"\n";
  std::cout<<buy;
}

