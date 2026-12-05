#include <bits/stdc++.h>
#include <cassert>

struct Order{
  int price;
  int qty;
  bool live;
};

struct Level{
  int price;
  std::vector<int> ids;
  int head = 0;
};

bool comes_first(const Level& a , const Level& b){
  return a.price > b.price;
}

bool comes_first_bid(const Level& a , const Level& b){
  return a.price < b.price;
}

void add_sell(std::vector<Order>& table, std::vector<Level>& book , 
              int id){

  int price = table[id].price;
  int pos = book.size();

  while(true){

    int left = pos - 1;

  if(pos == 0 || book[left].price >= price){
     
    if(pos > 0 && book[left].price == price){
      book[left].ids.push_back(id);
      break;
    }

    book.insert(book.begin() + pos , Level(price , {id}));
    break;
  }

  else{
    pos --;
    continue;
  }
  }
}

void add_buy(std::vector<Order>& table , std::vector<Level>& bids ,
             int id){
    
  int pos = bids.size();
  int price = table[id].price;

  while(true){

    int left = pos - 1;

    if(pos == 0 || bids[left].price <= price){

      if(pos > 0 && bids[left].price == price){
        bids[left].ids.push_back(id);
        break;
      }

      bids.insert(bids.begin() + pos , Level(price , {id}));
      break;
    }

    else{
      pos--;
      continue;
    }
  }
}

void print_book(std::vector<Order>& table , std::vector<Level>& book){

  for(const Level& lv : book){

    std::cout<<lv.price<<" ";

    for(int i = lv.head ; i < static_cast<int>(lv.ids.size()) ; i++){
      int id = static_cast<int>(lv.ids[i]);
      std::cout<<"id("<<id<<") "<<"qty("<<table[id].qty<<") ";
    }

    std::cout<<"\n";
  }
}

void match_buy(std::vector<Order>& table , std::vector<Level>& book,
               int buy_id){

  while(table[buy_id].qty > 0  && !book.empty()){

    Level& top = book.back();

    if(top.price > table[buy_id].price){
      break;
    }

    if(top.head == static_cast<int>(top.ids.size())){
      book.pop_back();
      continue;
    }

    int id = top.ids[top.head];
    Order& o = table[id];
    Order& b = table[buy_id];

    if(!o.live){
      top.head++;
      continue;
    }

    int t = std::min(b.qty , o.qty);

    b.qty -= t;
    o.qty -= t;

    if(o.qty == 0){
      top.head++;
    }

  }
}

void match_sell(std::vector<Order>& table , std::vector<Level>& bids,
                int sell_id){

  while(table[sell_id].qty > 0 && !bids.empty()){

    Level& top = bids.back();

    if(top.price < table[sell_id].price){
      break;
    }

    if(top.head == static_cast<int>(top.ids.size())){
      bids.pop_back();
      continue;
    }

    int id = static_cast<int>(top.ids[top.head]);
    Order& o = table[id];
    Order& s = table[sell_id];

    if(!o.live){
      top.head++;
      continue;
    }

    int t = std::min(o.qty , s.qty);

    o.qty -= t;
    s.qty -= t;

    if(o.qty == 0){
      top.head++;
    }

  }
}

void submit_buy(std::vector<Order>& table , std::vector<Level>& book ,
                std::vector<Level>& bids, int price , int qty){

  table.push_back({price , qty , true});

  int id = static_cast<int>(table.size() - 1);

  match_buy(table , book , id);

  if(table[id].qty > 0){

    add_buy(table,bids,id);
  }
}

void submit_sell(std::vector<Order>& table , std::vector<Level>& book ,
                 std::vector<Level>& bids , int price , int qty){

  table.push_back({price , qty , true});

  int id = static_cast<int>(table.size() - 1);

  match_sell(table , bids , id);

  if(table[id].qty > 0){
    add_sell(table , book , id);
  }
}

void submit_market_sell(std::vector<Order>& table , std::vector<Level>& bids ,
                        int qty){

  table.push_back({INT_MIN , qty , true});
  int id = static_cast<int>(table.size()-1);

  if(bids.empty()){
    table[id].live = false;
  }

  match_sell(table,bids,id);

  if(table[id].qty > 0){
    table[id].live = false;
  }
}

void submit_market_buy(std::vector<Order>& table , std::vector<Level>& book,
                       int qty){

  table.push_back({INT_MAX , qty , true});
  int id = static_cast<int>(table.size()-1);

  if(book.empty()){
    table[id].live = false;
  }

  match_buy(table,book,id);

  if(table[id].qty > 0){
    table[id].live = false;
  }
}

bool cancel(std::vector<Order>& table , int id){

  if( id <= 0 || id >= static_cast<int>(table.size())) return false;

  if(!table[id].live) return false;

  if(table[id].qty == 0) return false;

  table[id].live = false;

  return true;
}

int main(){

  std::vector<Order> table;
  std::vector<Level> book;
  std::vector<Level> bids;

  table.push_back({0,0,false});

  submit_buy(table,book,bids,103,1);
  submit_buy(table,book,bids,105,1);
  submit_buy(table,book,bids,101,1);
  submit_buy(table,book,bids,104,1);
  submit_buy(table,book,bids,102,1);
  submit_buy(table,book,bids,103,1);

  assert(bids.size() == 5);
  assert(bids[0].price == 101);
  assert(bids[2].ids[0] == 1);
  assert(bids[2].ids[1] == 6);

}

