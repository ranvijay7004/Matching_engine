#include <cassert>
#include <iostream>
 
#include "../src/Engine.h"
 
using namespace exchange::core;
 
// Every test follows the same three steps:
//   1. SETUP   a fresh engine and some resting orders
//   2. ACT     submit or cancel something
//   3. CHECK   assert exactly what the book should look like now
//
// An OrderId is (generation | slot). To look at the order itself we first
// take the slot out of the id, which is what ord() does.
 
static Order& ord(Engine& e, OrderId id) {
    return e.orders.table[id_slot(id)];
}
 
static void test_empty_book() {
    Engine e(16);
    assert(e.book.best_ask == NO_ASK);
    assert(e.book.best_bid == NO_BID);
}
 
static void test_orders_that_do_not_cross_just_rest() {
    Engine e(16);
    OrderId b = e.submit_buy(100, 5);
    OrderId s = e.submit_sell(101, 3);
 
    assert(b != NO_ORDER && s != NO_ORDER);
    assert(ord(e, b).live == 1);
    assert(ord(e, s).live == 1);
    assert(e.book.best_bid == 100);
    assert(e.book.best_ask == 101);
}
 
static void test_exact_cross_fills_both_sides() {
    Engine e(16);
    OrderId b = e.submit_buy(100, 5);
    OrderId s = e.submit_sell(99, 5);
 
    assert(b != NO_ORDER);
    assert(s != NO_ORDER);
    assert(ord(e, b).live == 0);
    assert(ord(e, s).live == 0);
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
 
    assert(s != NO_ORDER);
    assert(b != NO_ORDER);
    assert(ord(e, s).live == 0);
    assert(ord(e, b).live == 0);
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
 
    assert(b != NO_ORDER);
    assert(ord(e, b).live == 0);
    assert(ord(e, s).live == 1);
    assert(ord(e, s).qty == 6);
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
 
    assert(b != NO_ORDER);
    assert(ord(e, b).qty == 7);
    assert(ord(e, b).side == 0);
    assert(ord(e, b).live == 1);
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
 
    assert(ord(e, a).live == 0);
    assert(ord(e, b).live == 1);
    assert(ord(e, b).qty == 5);
    assert(e.book.asks[101].head == id_slot(b));
    assert(e.book.asks[101].tail == id_slot(b));
    assert(e.book.best_ask == 101);
}
 
static void test_price_priority_cheaper_seller_first() {
    Engine e(16);
    OrderId expensive = e.submit_sell(102, 5);
    OrderId cheap     = e.submit_sell(101, 5);
    assert(e.book.best_ask == 101);
 
    e.submit_buy(102, 5);
 
    assert(ord(e, cheap).live == 0);
    assert(ord(e, expensive).live == 1);
    assert(e.book.best_ask == 102);
}
 
static void test_buy_sweeps_several_levels() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    OrderId b = e.submit_sell(101, 3);
    OrderId c = e.submit_sell(102, 4);
 
    OrderId r = e.submit_buy(102, 10);
 
    assert(r != NO_ORDER);
    assert(ord(e, r).live == 0);
    assert(ord(e, a).live == 0);
    assert(ord(e, b).live == 0);
    assert(ord(e, c).live == 1);
    assert(ord(e, c).qty == 2);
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
 
    assert(r != NO_ORDER);
    assert(ord(e, r).qty == 2);
    assert(ord(e, r).price == 101);
    assert(e.book.best_ask == 102);
    assert(e.book.best_bid == 101);
    assert(ord(e, c).qty == 4);
}
 
static void test_sell_sweeps_bids_then_rests_leftover() {
    Engine e(16);
    OrderId x = e.submit_buy(100, 5);
    OrderId y = e.submit_buy(99, 3);
 
    OrderId r = e.submit_sell(99, 10);
 
    assert(r != NO_ORDER);
    assert(ord(e, r).qty == 2);
    assert(ord(e, r).side == 1);
    assert(e.book.best_bid == NO_BID);
    assert(e.book.best_ask == 99);
 
    // the seller gets the better price for each resting buyer
    assert(e.trades.size() == 2);
    assert(e.trades[0].price == 100 && e.trades[0].qty == 5);
    assert(e.trades[0].buy_id == x && e.trades[0].sell_id == r);
    assert(e.trades[1].price == 99 && e.trades[1].qty == 3);
    assert(e.trades[1].buy_id == y && e.trades[1].sell_id == r);
}
 
static void test_market_buy_sweeps_and_discards_leftover() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    OrderId b = e.submit_sell(102, 3);
 
    OrderId m = e.market_buy(10);
 
    assert(m != NO_ORDER);
    assert(ord(e, m).live == 0);
    assert(ord(e, a).live == 0);
    assert(ord(e, b).live == 0);
 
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
 
    assert(m != NO_ORDER);
    assert(ord(e, a).live == 0);
    assert(ord(e, b).live == 0);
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
 
    assert(m != NO_ORDER && n != NO_ORDER);
    assert(e.trades.empty());
    assert(e.book.best_ask == NO_ASK);
    assert(e.book.best_bid == NO_BID);
    assert(ord(e, m).live == 0);
}
 
static void test_market_buy_partial_takes_only_what_it_needs() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    OrderId b = e.submit_sell(150, 5);
 
    e.market_buy(7);
 
    assert(ord(e, a).live == 0);
    assert(ord(e, b).live == 1);
    assert(ord(e, b).qty == 3);
    assert(e.book.best_ask == 150);
    assert(e.book.best_bid == NO_BID);
}
 
static void test_market_orders_give_slots_back() {
    Engine e(2);
    for (int i = 0; i < 10; ++i) {
        assert(e.market_buy(1) != NO_ORDER);
        assert(e.market_sell(1) != NO_ORDER);
    }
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
    assert(s != NO_ORDER && b != NO_ORDER);
 
    // both slots are free again, so two new orders fit in a table of 2
    OrderId x = e.submit_sell(110, 1);
    OrderId y = e.submit_sell(111, 1);
    assert(x != NO_ORDER && y != NO_ORDER);
}
 
static void test_cancel_from_the_middle() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    OrderId b = e.submit_sell(101, 5);
    OrderId c = e.submit_sell(101, 5);
 
    e.cancel(b);
 
    assert(ord(e, b).live == 0);
    assert(e.book.asks[101].head == id_slot(a));
    assert(e.book.asks[101].tail == id_slot(c));
    assert(ord(e, a).next == id_slot(c));
    assert(ord(e, c).prev == id_slot(a));
    assert(e.book.best_ask == 101);
 
    e.submit_buy(101, 10);
    assert(ord(e, a).live == 0);
    assert(ord(e, c).live == 0);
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
    e.cancel(NO_ORDER);
    e.cancel(make_id(1000000, 0));
    e.cancel(make_id(7, 0));
 
    assert(ord(e, a).live == 0);
    assert(e.book.best_ask == NO_ASK);
 
    OrderId b = e.submit_sell(105, 2);
    OrderId c = e.submit_sell(106, 2);
    assert(b != c);
}
 
static void test_freed_slot_is_reused_with_a_new_generation() {
    Engine e(16);
    OrderId a = e.submit_sell(101, 5);
    e.cancel(a);
    OrderId b = e.submit_sell(105, 2);
 
    assert(id_slot(b) == id_slot(a));
    assert(id_generation(b) == id_generation(a) + 1);
    assert(b != a);
    assert(ord(e, b).price == 105);
    assert(e.book.best_ask == 105);
}
 
static void test_table_full() {
    Engine e(2);
    OrderId a = e.submit_sell(101, 1);
    OrderId b = e.submit_sell(102, 1);
    assert(a != NO_ORDER && b != NO_ORDER);
 
    OrderId c = e.submit_buy(50, 1);
    assert(c == NO_ORDER);
    assert(e.book.best_bid == NO_BID);
 
    e.cancel(a);
    OrderId d = e.submit_buy(50, 1);
    assert(d != NO_ORDER);
    assert(e.book.best_bid == 50);
}
 
static void test_lowest_and_highest_prices() {
    Engine e(16);
    OrderId lo = e.submit_buy(0, 1);
    OrderId hi = e.submit_sell(65535, 1);
 
    assert(lo != NO_ORDER && hi != NO_ORDER);
    assert(e.book.best_bid == 0);
    assert(e.book.best_ask == 65535);
 
    e.cancel(lo);
    e.cancel(hi);
    assert(e.book.best_bid == NO_BID);
    assert(e.book.best_ask == NO_ASK);
}
 
// ---- the new part: ids with a generation ----
 
static void test_id_packing_round_trip() {
    OrderId id = make_id(9, 2);
    assert(id == (OrderId(2) << 32 | 9));
    assert(id_slot(id) == 9);
    assert(id_generation(id) == 2);
 
    OrderId big = make_id(0xFFFFFFFE, 0xFFFFFFFF);
    assert(id_slot(big) == 0xFFFFFFFE);
    assert(id_generation(big) == 0xFFFFFFFF);
 
    assert(id_slot(NO_ORDER) == NONE);
}
 
static void test_first_id_has_generation_zero() {
    Engine e(4);
    OrderId a = e.submit_sell(101, 5);
    assert(id_generation(a) == 0);
}
 
static void test_stale_cancel_after_cancel_does_not_hit_new_order() {
    Engine e(1);
    OrderId ann = e.submit_sell(101, 5);
    e.cancel(ann);
    OrderId bob = e.submit_sell(102, 3);
 
    assert(id_slot(bob) == id_slot(ann));
    assert(bob != ann);
 
    e.cancel(ann);
 
    assert(ord(e, bob).live == 1);
    assert(ord(e, bob).qty == 3);
    assert(e.book.best_ask == 102);
}
 
static void test_stale_cancel_after_fill_does_not_hit_new_order() {
    Engine e(2);
    OrderId ann = e.submit_sell(101, 5);
    e.submit_buy(101, 5);
 
    OrderId bob   = e.submit_sell(102, 3);
    OrderId carol = e.submit_sell(103, 2);
    assert(id_slot(bob) == id_slot(ann) || id_slot(carol) == id_slot(ann));
 
    e.cancel(ann);
 
    assert(ord(e, bob).live == 1);
    assert(ord(e, carol).live == 1);
    assert(e.book.best_ask == 102);
}
 
static void test_cancel_with_the_current_id_still_works() {
    Engine e(1);
    OrderId ann = e.submit_sell(101, 5);
    e.cancel(ann);
    OrderId bob = e.submit_sell(102, 3);
 
    e.cancel(bob);
    assert(ord(e, bob).live == 0);
    assert(e.book.best_ask == NO_ASK);
}
 
static void test_generation_goes_up_on_every_free() {
    Engine e(4);
    OrderId a = e.submit_sell(101, 5);
    uint32_t g = id_generation(a);
    e.cancel(a);
    OrderId b = e.submit_sell(101, 5);
    assert(id_slot(b) == id_slot(a));
    assert(id_generation(b) == g + 1);
    e.cancel(b);
    OrderId c = e.submit_sell(101, 5);
    assert(id_generation(c) == g + 2);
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
    test_freed_slot_is_reused_with_a_new_generation();
    test_table_full();
    test_lowest_and_highest_prices();
    test_id_packing_round_trip();
    test_first_id_has_generation_zero();
    test_stale_cancel_after_cancel_does_not_hit_new_order();
    test_stale_cancel_after_fill_does_not_hit_new_order();
    test_cancel_with_the_current_id_still_works();
    test_generation_goes_up_on_every_free();
    std::cout << "all tests passed\n";
}
 
