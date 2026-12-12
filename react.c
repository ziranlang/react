#include "../ui/components.h"

/* A root is a ZX child binding. The UI host evaluates it on refresh. Each
 * mounted instance owns its hooks, never the view or process as a whole. */
static zx_value active;
static unsigned next_id;

static zx_value instance(zx_value render) {
  zx_value frame = zxv_object();
  u_set(frame, "render", render);
  u_set(frame, "hooks", zxv_array());
  u_set(frame, "children", zxv_object());
  return frame;
}

static zx_value draw(zx_value frame, zx_value props, int root) {
  zx_value parent = root ? zxv_undefined() : active;
  active = frame;
  u_number(frame, "cursor", 0);
  u_number(frame, "ordinal", 0);
  u_set(frame, "next", zxv_object());
  zx_value render = u_get(frame, "render");
  zx_value view = root ? zxv_call0(render) : zxv_call1(render, props);
  active = parent;
  if (u_num(frame, "cursor") != zxv_length(u_get(frame, "hooks"))) {
    zxv_throw(zxv_string("Fewer hooks than the previous render"));
  }
  u_set(frame, "mounted", zxv_boolean(1));
  u_set(frame, "children", u_get(frame, "next"));
  return view;
}

static zx_value refresh(zx_value frame, zx_value args) {
  (void)args;
  return draw(frame, zxv_undefined(), 1);
}

zx_value react_root(zx_value render) {
  return zxv_bind(refresh, instance(render));
}

static void require_render(void) {
  if (!u_is_object(active)) {
    zxv_throw(zxv_string("Hooks and components require an active ZX render"));
  }
}

/* Positional children retain their slots. Keyed siblings can change order.
 * Only children visited this pass survive to the next one. */
static zx_value child(zx_value render, zx_value args) {
  require_render();
  zx_value props = u_at(args, 0);
  zx_value next = u_get(active, "next"), previous = u_get(active, "children");
  zx_value key = u_get(props, "key");
  double ordinal = u_num(active, "ordinal");
  u_number(active, "ordinal", ordinal + 1);
  /* Distinct prefixes keep an explicit key such as "0" separate from slot 0. */
  zx_value identity = u_is_undefined(key) || u_is_null(key)
                          ? u_number_suffix(zxv_string("slot:"), ordinal, "")
                          : zxv_concat(zxv_string("key:"), zxv_to_string(key));
  if (!u_is_undefined(zxv_get(next, identity))) {
    zxv_throw(zxv_string("Duplicate component key"));
  }
  zx_value frame = zxv_get(previous, identity);
  if (u_is_undefined(frame) || !zxv_equal(u_get(frame, "render"), render)) {
    frame = instance(render);
  }
  zxv_set(next, identity, frame);
  return draw(frame, props, 0);
}

zx_value react_component(zx_value render) {
  return zxv_bind(child, render);
}

static zx_value hook(const char *kind) {
  require_render();
  zx_value hooks = u_get(active, "hooks");
  size_t index = (size_t)u_num(active, "cursor");
  u_number(active, "cursor", index + 1);
  if (index < u_length(hooks)) {
    zx_value slot = u_at(hooks, index);
    if (!u_is(u_get(slot, "kind"), kind)) {
      zxv_throw(zxv_string("Hook order changed"));
    }
    return slot;
  }
  if (zxv_truth(u_get(active, "mounted"))) {
    zxv_throw(zxv_string("More hooks than the previous render"));
  }
  zx_value slot = zxv_object();
  u_set(slot, "kind", zxv_string(kind));
  u_push(hooks, slot);
  return slot;
}

static zx_value dispatch(zx_value slot, zx_value args) {
  zx_value action = u_at(args, 0), value = u_get(slot, "value");
  zx_value reducer = u_get(slot, "reducer");
  if (u_is_function(reducer)) {
    value = zxv_call2(reducer, value, action);
  } else {
    value = u_is_function(action) ? zxv_call1(action, value) : action;
  }
  u_set(slot, "value", value);
  return zxv_undefined();
}

static zx_value state(zx_value slot, zx_value initial, zx_value init,
                      zx_value reducer) {
  u_set(slot, "reducer", reducer);
  if (u_is_undefined(u_get(slot, "dispatch"))) {
    zx_value value = initial;
    if (u_is_function(init)) {
      value = zxv_call1(init, initial);
    } else if (u_is_undefined(reducer)) {
      value = u_eval(initial);
    }
    u_set(slot, "value", value);
    u_set(slot, "dispatch", zxv_bind(dispatch, slot));
  }
  zx_value pair = zxv_array();
  u_push(pair, u_get(slot, "value"));
  u_push(pair, u_get(slot, "dispatch"));
  return pair;
}

zx_value react_state(zx_value initial) {
  return state(hook("state"), initial, zxv_undefined(), zxv_undefined());
}

zx_value react_reducer(zx_value reducer, zx_value initial, zx_value init) {
  return state(hook("reducer"), initial, init, reducer);
}

static zx_value ref(zx_value initial) {
  zx_value result = zxv_object();
  u_set(result, "current", initial);
  return result;
}

zx_value react_create_ref(void) {
  return ref(zxv_null());
}

zx_value react_ref(zx_value initial) {
  zx_value slot = hook("ref");
  if (u_is_undefined(u_get(slot, "ref"))) {
    u_set(slot, "ref", ref(initial));
  }
  return u_get(slot, "ref");
}

zx_value react_id(void) {
  zx_value slot = hook("id");
  if (u_is_undefined(u_get(slot, "id"))) {
    u_set(slot, "id", u_number_suffix(zxv_string("zx-"), ++next_id, ""));
  }
  return u_get(slot, "id");
}

static int same_value(zx_value a, zx_value b) {
  if (zxv_is_number(a) && zxv_is_number(b)) {
    double x = zxv_as_number(a), y = zxv_as_number(b);
    if (x == 0 && y == 0) {
      return 1.0 / x == 1.0 / y;
    }
    return x == y || (x != x && y != y);
  }
  return zxv_equal(a, b);
}

static int same_deps(zx_value a, zx_value b) {
  if (!zxv_is_array(a) || !zxv_is_array(b) || u_length(a) != u_length(b)) {
    return 0;
  }
  for (size_t i = 0; i < u_length(a); i++) {
    if (!same_value(u_at(a, i), u_at(b, i))) {
      return 0;
    }
  }
  return 1;
}

static zx_value memo(zx_value slot, zx_value fn, zx_value deps, int compute) {
  if (!same_deps(u_get(slot, "deps"), deps)) {
    u_set(slot, "value", compute ? zxv_call0(fn) : fn);
    u_set(slot, "deps", deps);
  }
  return u_get(slot, "value");
}

zx_value react_memo(zx_value fn, zx_value deps) {
  return memo(hook("memo"), fn, deps, 1);
}

zx_value react_callback(zx_value fn, zx_value deps) {
  return memo(hook("callback"), fn, deps, 0);
}

#include "elements.h"
