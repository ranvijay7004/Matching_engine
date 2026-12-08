#include <cassert>
#include <iostream>
 
#include "../src/Engine.h"
 
using namespace exchange::core;
 
// Every test follows the same three steps:
//   1. SETUP   a fresh engine and some resting orders
//   2. ACT     submit or cancel something
//   3. CHECK   assert exactly what the book should look like now
 
static void test_empty_book() {
    Engine e(16);
    assert(e.book.best_ask == NO_ASK);
    assert(e.book.best_bid == NO_BID);
}
 
static void test_orders_that_do_not_cross_just_rest() {
    Engine e(16);
    OrderId b = e.submit_buy(100, 5);
    OrderId s = e.submit_sell(101, 3);
 
    assert(b != NONE && s != NONE);
    assert(e.orders.table[b].live == 1);
    assert(e.orders.table[s].live == 1);
    assert(e.book.best_bid == 100);
    assert(e.book.best_ask == 101);
}
 
static void test_exact_cross_fills_both_sides() {
    Engine e(16);
    OrderId b = e.submit_buy(100, 5);
    OrderId s = e.submit_sell(99, 5);
 
    assert(b != NONE);
    assert(s != NONE);
    assert(e.orders.table[b].live == 0);
    assert(e.orders.table[s].live == 0);
    assert(e.book.best_bid == NO_BID);
    assert(e.book.best_ask == NO_ASK);
 
    // the trade happens at the RESTING order's price (the buy, 100)
    assert(e.trades.size() == 1);
    assert(e.trades[0].price == 100);
    assert(e.trades[0].qty == 5);
    assert(e.trades[0].buy_id == b);
    assert(e.trades[0].sell_id == s);
}
 
static void test_exact_cross_sell_first() {
    Engine e(16);
    OrderId s = e.submit_sell(99, 5);
    OrderId b = e.submit_buy(100, 5);
 
    assert(s != NONE);
    assert(b != NONE);
    assert(e.orders.table[s].live == 0);
    assert(e.orders.table[b].live == 0);
    assert(e.book.best_bid == NO_BID);
    assert(e.book.best_ask == NO_ASK);
 
    // resting order was the sell at 99, so the trade price is 99
    assert(e.trades.size() == 1);
    assert(e.trades[0].price == 99);
    assert(e.trades[0].qty == 5);
    assert(e.trades[0].buy_id == b);
    assert(e.trades[0].sell_id == s);
}
 
static void test_no_trade_when_nothing_crosses() {
    Engine e(16);
    e.submit_buy(100, 5);
    e.submit_sell(101, 5);
    assert(e.trades.empty());
}
 
static void test_partial_fill_resting_order_stays() {
    Engine e(16);
    OrderId s = e.submit_sell(101, 10);
    OrderId b = e.submit_buy(101, 4);
 
    assert(b != NONE);
    assert(e.orders.table[b].live == 0);
    assert(e.orders.table[s].live == 1);
    assert(e.orders.table[s].qty == 6);
    assert(e.book.best_ask == 101);
    assert(e.book.best_bid == NO_BID);
 
    assert(e.trades.size() == 1);
    assert(e.trades[0].price == 101);
    assert(e.trades[0].qty == 4);
    assert(e.trades[0].buy_id == b);
    assert(e.trades[0].sell_id == s);
}
 
static void test_partial_fill_incoming_leftover_rests() {
    Engine e(16);
    OrderId s = e.submit_sell(101, 3);
    OrderId b = e.submit_buy(101, 10);
 
    assert(b != NONE);
    assert(e.orders.table[b].qty == 7);
    assert(e.orders.table[b].side == 0);
    assert(e.orders.table[b].live == 1);
    assert(e.book.best_ask == NO_ASK);
    assert(e.book.best_bid == 101);
 
    assert(e.trades.size() == 1);
    assert(e.trades[0].qty == 3);
    assert(e.trades[0].buy_id == b);
    assert(e.trades[0].sell_id == s);
}
 
static void test_time_priority_same_price() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    OrderId b = e.submit_sell(101, 5);
    e.submit_buy(101, 5);
 
    assert(e.orders.table[a].live == 0);
    assert(e.orders.table[b].live == 1);
    assert(e.orders.table[b].qty == 5);
    assert(e.book.asks[101].head == b);
    assert(e.book.asks[101].tail == b);
    assert(e.book.best_ask == 101);
}
 
static void test_price_priority_cheaper_seller_first() {
    Engine e(16);
    OrderId expensive = e.submit_sell(102, 5);
    OrderId cheap     = e.submit_sell(101, 5);
    assert(e.book.best_ask == 101);
 
    e.submit_buy(102, 5);
 
    assert(e.orders.table[cheap].live == 0);
    assert(e.orders.table[expensive].live == 1);
    assert(e.book.best_ask == 102);
}
 
static void test_buy_sweeps_several_levels() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    OrderId b = e.submit_sell(101, 3);
    OrderId c = e.submit_sell(102, 4);
 
    OrderId r = e.submit_buy(102, 10);
 
    assert(r != NONE);
    assert(e.orders.table[r].live == 0);
    assert(e.orders.table[a].live == 0);
    assert(e.orders.table[b].live == 0);
    assert(e.orders.table[c].live == 1);
    assert(e.orders.table[c].qty == 2);
    assert(e.book.best_ask == 102);
    assert(e.book.best_bid == NO_BID);
 
    // the example from the lesson: 3 trades, each at the resting price
    assert(e.trades.size() == 3);
    assert(e.trades[0].price == 101 && e.trades[0].qty == 5);
    assert(e.trades[0].buy_id == r && e.trades[0].sell_id == a);
    assert(e.trades[1].price == 101 && e.trades[1].qty == 3);
    assert(e.trades[1].buy_id == r && e.trades[1].sell_id == b);
    assert(e.trades[2].price == 102 && e.trades[2].qty == 2);
    assert(e.trades[2].buy_id == r && e.trades[2].sell_id == c);
}
 
static void test_buy_sweeps_then_rests_leftover() {
    Engine e(16);
    e.submit_sell(101, 5);
    e.submit_sell(101, 3);
    OrderId c = e.submit_sell(102, 4);
 
    OrderId r = e.submit_buy(101, 10);
 
    assert(r != NONE);
    assert(e.orders.table[r].qty == 2);
    assert(e.orders.table[r].price == 101);
    assert(e.book.best_ask == 102);
    assert(e.book.best_bid == 101);
    assert(e.orders.table[c].qty == 4);
}
 
static void test_sell_sweeps_bids_then_rests_leftover() {
    Engine e(16);
    OrderId x = e.submit_buy(100, 5);
    OrderId y = e.submit_buy(99, 3);
 
    OrderId r = e.submit_sell(99, 10);
 
    assert(r != NONE);
    assert(e.orders.table[r].qty == 2);
    assert(e.orders.table[r].side == 1);
    assert(e.book.best_bid == NO_BID);
    assert(e.book.best_ask == 99);
 
    // the seller gets the better price for each resting buyer
    assert(e.trades.size() == 2);
    assert(e.trades[0].price == 100 && e.trades[0].qty == 5);
    assert(e.trades[0].buy_id == x && e.trades[0].sell_id == r);
    assert(e.trades[1].price == 99 && e.trades[1].qty == 3);
    assert(e.trades[1].buy_id == y && e.trades[1].sell_id == r);
}
 
static void test_trades_accumulate_until_cleared() {
    Engine e(16);
    e.submit_sell(101, 5);
    e.submit_buy(101, 2);
    e.submit_buy(101, 2);
    assert(e.trades.size() == 2);
 
    e.trades.clear();
    assert(e.trades.empty());
    e.submit_buy(101, 1);
    assert(e.trades.size() == 1);
    assert(e.trades[0].qty == 1);
}
 
static void test_filled_incoming_slot_is_given_back() {
    Engine e(2);
    OrderId s = e.submit_sell(101, 5);
    OrderId b = e.submit_buy(101, 5);
    assert(s != NONE && b != NONE);
 
    // both slots are free again, so two new orders fit in a table of 2
    OrderId x = e.submit_sell(110, 1);
    OrderId y = e.submit_sell(111, 1);
    assert(x != NONE && y != NONE);
}
 
static void test_cancel_from_the_middle() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    OrderId b = e.submit_sell(101, 5);
    OrderId c = e.submit_sell(101, 5);
 
    e.cancel(b);
 
    assert(e.orders.table[b].live == 0);
    assert(e.book.asks[101].head == a);
    assert(e.book.asks[101].tail == c);
    assert(e.orders.table[a].next == c);
    assert(e.orders.table[c].prev == a);
    assert(e.book.best_ask == 101);
 
    e.submit_buy(101, 10);
    assert(e.orders.table[a].live == 0);
    assert(e.orders.table[c].live == 0);
    assert(e.book.best_ask == NO_ASK);
}
 
static void test_cancel_best_moves_best_price() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    OrderId b = e.submit_sell(102, 5);
 
    e.cancel(a);
    assert(e.book.best_ask == 102);
    e.cancel(b);
    assert(e.book.best_ask == NO_ASK);
}
 
static void test_cancel_bid_side() {
    Engine e(16);
    OrderId a = e.submit_buy(100, 5);
    OrderId b = e.submit_buy(99, 5);
 
    e.cancel(a);
    assert(e.book.best_bid == 99);
    e.cancel(b);
    assert(e.book.best_bid == NO_BID);
}
 
static void test_cancel_non_best_leaves_best_alone() {
    Engine e(16);
    e.submit_sell(101, 5);
    OrderId far = e.submit_sell(150, 5);
 
    e.cancel(far);
    assert(e.book.best_ask == 101);
}
 
static void test_cancel_twice_and_bad_ids_do_nothing() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
 
    e.cancel(a);
    e.cancel(a);
    e.cancel(NONE);
    e.cancel(1000000);
    e.cancel(7);
 
    assert(e.orders.table[a].live == 0);
    assert(e.book.best_ask == NO_ASK);
 
    OrderId b = e.submit_sell(105, 2);
    OrderId c = e.submit_sell(106, 2);
    assert(b != c);
}
 
static void test_freed_slot_is_reused() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    e.cancel(a);
    OrderId b = e.submit_sell(105, 2);
 
    assert(b == a);
    assert(e.orders.table[b].price == 105);
    assert(e.book.best_ask == 105);
}
 
static void test_table_full() {
    Engine e(2);
    OrderId a = e.submit_sell(101, 1);
    OrderId b = e.submit_sell(102, 1);
    assert(a != NONE && b != NONE);
 
    OrderId c = e.submit_buy(50, 1);
    assert(c == NONE);
    assert(e.book.best_bid == NO_BID);
 
    e.cancel(a);
    OrderId d = e.submit_buy(50, 1);
    assert(d != NONE);
    assert(e.book.best_bid == 50);
}
 
static void test_lowest_and_highest_prices() {
    Engine e(16);
    OrderId lo = e.submit_buy(0, 1);
    OrderId hi = e.submit_sell(65535, 1);
 
    assert(lo != NONE && hi != NONE);
    assert(e.book.best_bid == 0);
    assert(e.book.best_ask == 65535);
 
    e.cancel(lo);
    e.cancel(hi);
    assert(e.book.best_bid == NO_BID);
    assert(e.book.best_ask == NO_ASK);
}
 
static void test_market_buy_sweeps_and_discards_leftover() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    OrderId b = e.submit_sell(102, 3);
 
    OrderId m = e.market_buy(10);
 
    assert(m != NONE);
    assert(e.orders.table[m].live == 0);
    assert(e.orders.table[a].live == 0);
    assert(e.orders.table[b].live == 0);
 
    assert(e.trades.size() == 2);
    assert(e.trades[0].price == 101 && e.trades[0].qty == 5);
    assert(e.trades[1].price == 102 && e.trades[1].qty == 3);
    assert(e.trades[0].buy_id == m && e.trades[1].buy_id == m);
 
    // the 2 units that found no seller are thrown away, nothing rests
    assert(e.book.best_ask == NO_ASK);
    assert(e.book.best_bid == NO_BID);
}
 
static void test_market_sell_sweeps_and_discards_leftover() {
    Engine e(16);
    OrderId a = e.submit_buy(100, 5);
    OrderId b = e.submit_buy(99, 3);
 
    OrderId m = e.market_sell(10);
 
    assert(m != NONE);
    assert(e.orders.table[a].live == 0);
    assert(e.orders.table[b].live == 0);
    assert(e.trades.size() == 2);
    assert(e.trades[0].price == 100 && e.trades[0].qty == 5);
    assert(e.trades[1].price == 99 && e.trades[1].qty == 3);
    assert(e.trades[0].sell_id == m && e.trades[1].sell_id == m);
    assert(e.book.best_ask == NO_ASK);
    assert(e.book.best_bid == NO_BID);
}
 
static void test_market_order_on_empty_book() {
    Engine e(16);
    OrderId m = e.market_buy(5);
    OrderId n = e.market_sell(5);
 
    assert(m != NONE && n != NONE);
    assert(e.trades.empty());
    assert(e.book.best_ask == NO_ASK);
    assert(e.book.best_bid == NO_BID);
    assert(e.orders.table[m].live == 0);
}
 
static void test_market_buy_partial_takes_only_what_it_needs() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    OrderId b = e.submit_sell(150, 5);
 
    e.market_buy(7);
 
    assert(e.orders.table[a].live == 0);
    assert(e.orders.table[b].live == 1);
    assert(e.orders.table[b].qty == 3);
    assert(e.book.best_ask == 150);
    assert(e.book.best_bid == NO_BID);
}
 
static void test_market_orders_give_slots_back() {
    Engine e(2);
    for (int i = 0; i < 10; ++i) {
        assert(e.market_buy(1) != NONE);
        assert(e.market_sell(1) != NONE);
    }
}
 
int main() {
    test_empty_book();
    test_orders_that_do_not_cross_just_rest();
    test_exact_cross_fills_both_sides();
    test_exact_cross_sell_first();
    test_no_trade_when_nothing_crosses();
    test_partial_fill_resting_order_stays();
    test_partial_fill_incoming_leftover_rests();
    test_time_priority_same_price();
    test_price_priority_cheaper_seller_first();
    test_buy_sweeps_several_levels();
    test_buy_sweeps_then_rests_leftover();
    test_sell_sweeps_bids_then_rests_leftover();
    test_market_buy_sweeps_and_discards_leftover();
    test_market_sell_sweeps_and_discards_leftover();
    test_market_order_on_empty_book();
    test_market_buy_partial_takes_only_what_it_needs();
    test_market_orders_give_slots_back();
    test_trades_accumulate_until_cleared();
    test_filled_incoming_slot_is_given_back();
    test_cancel_from_the_middle();
    test_cancel_best_moves_best_price();
    test_cancel_bid_side();
    test_cancel_non_best_leaves_best_alone();
    test_cancel_twice_and_bad_ids_do_nothing();
    test_freed_slot_is_reused();
    test_table_full();
    test_lowest_and_highest_prices();
    std::cout << "all tests passed\n";
}
 
