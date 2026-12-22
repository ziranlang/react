#ifndef ZIRAN_REACT_LATER_H
#define ZIRAN_REACT_LATER_H

#include "../ui/components.h"

/* Work that waits for a result. The functions get the state first and then the
 * value or the error; an error nobody expects stays an error nobody handled. */
#define after(awaitable, function, state)                                              \
  zxv_awaitable_react((awaitable), zxv_callback(function), zxv_callback(function),     \
                      (state))
#define after_delay(milliseconds, function, state)                                     \
  after(zxv_delay(zxv_number(milliseconds)), function, state)
#define on_value(awaitable, function, state)                                           \
  zxv_awaitable_react((awaitable), zxv_callback(function), zxv_callback(unexpected),   \
                      (state))

static zx_value unexpected(zx_value state, zx_value error) {
  (void)state;
  zxv_throw(error);
  return zxv_undefined();
}

/* A result that is already there. */
static inline zx_value settled(zx_value value) {
  zx_value result = zxv_awaitable_new();
  zxv_awaitable_settle(result, value, 0);
  return result;
}

static zx_value deliver(zx_value call, zx_value args) {
  return zxv_call2(zxv_get(call, zxv_number(0)), zxv_get(call, zxv_number(1)),
                   zxv_get(args, zxv_number(0)));
}

/* True for a result and for any object with a "then" function. */
static inline int waits(zx_value value) {
  return zxv_is_array(zxv_promise_info(value)) ||
         (u_is_object(value) && u_is_function(u_get(value, "then")));
}

/* Passes what VALUE delivers to one of two functions, after the state. */
static inline void wait_for(zx_value value, zx_value done, zx_value failed,
                            zx_value state) {
  if (zxv_is_array(zxv_promise_info(value))) {
    zxv_awaitable_react(value, done, failed, state);
  } else {
    zxv_method2(value, "then", zxv_bind(deliver, zxv_list(done, state)),
                zxv_bind(deliver, zxv_list(failed, state)));
  }
}

/* Functions made with zxv_bind that settle the bound result. */
static zx_value settle_empty(zx_value result) {
  zxv_awaitable_settle(result, zxv_undefined(), 0);
  return zxv_undefined();
}

static zx_value settle_failed(zx_value result, zx_value args) {
  zxv_awaitable_settle(result, zxv_get(args, zxv_number(0)), 1);
  return zxv_undefined();
}

/* Settles a result with what zxv_protect returned. */
static inline void settle_outcome(zx_value result, zx_value outcome) {
  zxv_awaitable_settle(result, zxv_get(outcome, zxv_number(1)),
                       !zxv_truth(zxv_get(outcome, zxv_number(0))));
}

#endif
