/* Scalar channels are shared by Value, ValueXY and Color. Each running
 * animation owns a token so a stale frame cannot clobber a new animation. */
static zx_value anim_ref;

/* The components a platform view stands for, in the order View, Text, Image and
 * ScrollView, and the number of React state updates so far. */
static zx_value anim_hosts;

/* A frame time that never arrives. */
#define ANIM_IDLE 9007199254740991.0

static double anim_num(zx_value record, const char *name, double initial) {
  zx_value v = u_get(record, name);
  return zxv_is_number(v) ? u_value_number(v) : initial;
}

static zx_value anim_listeners(zx_value node);
static zx_value of_class(zx_value node, const char *name);
static zx_value motion_group(zx_value kind, zx_value args);
static zx_value motion_finished(void);
static zx_value loop_next(zx_value binding, zx_value args);

#include "native_interpolation.h"

static zx_value anim_read(zx_value v) {
  if (!u_is_object(v)) {
    return v;
  }
  zx_value getter = u_get(v, "__getValue");
  return u_is_function(getter) ? zxv_call0(getter) : v;
}

static zx_value anim_get(zx_value node, zx_value args) {
  (void)args;
  if (u_is_object(u_get(node, "x"))) {
    return zxv_record("x", anim_read(u_get(node, "x")), "y",
                      anim_read(u_get(node, "y")));
  }
  if (u_is_object(u_get(node, "r"))) {
    return rgba_text(u_value_number(anim_read(u_get(node, "r"))),
                     u_value_number(anim_read(u_get(node, "g"))),
                     u_value_number(anim_read(u_get(node, "b"))),
                     u_value_number(anim_read(u_get(node, "a"))));
  }
  return zxv_number(u_num(node, "base") + u_num(node, "offset"));
}

static zx_value anim_channels(zx_value node) {
  if (u_is_object(u_get(node, "x"))) {
    return zxv_list(zxv_string("x"), zxv_string("y"));
  }
  if (u_is_object(u_get(node, "r"))) {
    return zxv_list(zxv_string("r"), zxv_string("g"), zxv_string("b"), zxv_string("a"));
  }
  return zxv_undefined();
}

static zx_value anim_components(zx_value node, zx_value v) {
  v = anim_read(v);
  if (!u_is_object(u_get(node, "r")) || u_is_object(v)) {
    return v;
  }
  zx_value rgba = color_rgba(v);
  if (!zxv_is_number(rgba)) {
    zxv_throw(zxv_error(zxv_string("Invalid Animated.Color")));
  }
  double n = u_value_number(rgba);
  return zxv_record(
      "r", zxv_number(color_byte(n, 16777216)), "g", zxv_number(color_byte(n, 65536)),
      "b", zxv_number(color_byte(n, 256)), "a", zxv_number(color_byte(n, 1) / 255));
}

/* A copy lets a listener add or remove listeners while it runs. */
static void anim_tell(zx_value node, zx_value value) {
  zx_value listeners = zxv_method0(u_get(node, "listeners"), "slice");
  for (size_t i = 0; i < u_length(listeners); i++) {
    zxv_call1(u_get(u_at(listeners, i), "fn"), value);
  }
}

/* Views draw again only for a new value. Listeners hear every step. */
static void anim_notify(zx_value node) {
  zx_value value = anim_read(node);
  if (!zxv_equal(value, u_get(node, "seen"))) {
    u_set(node, "seen", value);
    u_number(node, "revision", u_num(node, "revision") + 1);
  }
  if (u_length(u_get(node, "listeners"))) {
    anim_tell(node, zxv_record("value", value));
  }
}

static int anim_node(zx_value value) {
  return u_is_object(value) && u_is_function(u_get(value, "__getValue"));
}

static zx_value anim_joint(zx_value binding, zx_value args) {
  (void)args;
  zxv_call1(u_get(binding, "fn"), anim_read(u_get(binding, "node")));
  return zxv_undefined();
}

static zx_value anim_listen(zx_value node, zx_value args) {
  zx_value number = zxv_number(u_num(node, "serial") + 1), id = zxv_to_string(number),
           entry = zxv_record("id", id, "fn", u_at(args, 0));
  u_set(node, "serial", number);
  /* A pair hears each axis and reports both. */
  if (u_is_object(u_get(node, "x"))) {
    zx_value joint =
        zxv_bind(anim_joint, zxv_record("node", node, "fn", u_at(args, 0)));
    u_set(entry, "x", zxv_method1(u_get(node, "x"), "addListener", joint));
    u_set(entry, "y", zxv_method1(u_get(node, "y"), "addListener", joint));
  }
  u_push(u_get(node, "listeners"), entry);
  return id;
}

static void anim_unhear(zx_value node, zx_value entry) {
  if (!u_is_undefined(u_get(entry, "x"))) {
    zxv_method1(u_get(node, "x"), "removeListener", u_get(entry, "x"));
    zxv_method1(u_get(node, "y"), "removeListener", u_get(entry, "y"));
  }
}

static zx_value anim_remove(zx_value node, zx_value args) {
  zx_value keep = zxv_array(), listeners = u_get(node, "listeners");
  for (size_t i = 0; i < u_length(listeners); i++) {
    zx_value entry = u_at(listeners, i);
    if (!zxv_equal(u_get(entry, "id"), u_at(args, 0))) {
      u_push(keep, entry);
    } else {
      anim_unhear(node, entry);
    }
  }
  u_set(node, "listeners", keep);
  return zxv_undefined();
}

static zx_value anim_clear(zx_value node, zx_value args) {
  (void)args;
  for (size_t i = 0; i < u_length(u_get(node, "listeners")); i++) {
    anim_unhear(node, u_at(u_get(node, "listeners"), i));
  }
  u_set(node, "listeners", zxv_array());
  return zxv_undefined();
}

static zx_value anim_has(zx_value node, zx_value args) {
  (void)args;
  return zxv_boolean(u_length(u_get(node, "listeners")) > 0);
}

static zx_value anim_json(zx_value node, zx_value args) {
  (void)args;
  return anim_read(node);
}

/* The classes of Animated for instanceof: all are nodes. */
static zx_value node_classes;

static zx_value node_class(const char *name) {
  if (!u_is_object(node_classes)) {
    node_classes = zxv_object();
  }
  zx_value found = u_get(node_classes, name);
  if (!u_is_object(found)) {
    found = zxv_object();
    u_set(node_classes, name, found);
    if (strcmp(name, "Node")) {
      zxv_set_prototype(found, node_class("Node"));
    }
  }
  return found;
}

static zx_value of_class(zx_value node, const char *name) {
  zxv_set_prototype(node, node_class(name));
  return node;
}

/* Gives the constructors in API their classes. */
static void name_classes(zx_value api) {
  static const char *const names[] = {"Node", "Value", "ValueXY", "Color",
                                      "Interpolation"};
  for (size_t i = 0; i < u_count(names); i++) {
    zx_value prototype = node_class(names[i]), make = u_get(api, names[i]);
    u_set(prototype, "constructor", make);
    u_set(make, "prototype", prototype);
  }
}

static zx_value anim_listeners(zx_value node) {
  of_class(node, "Node");
  u_set(node, "toJSON", zxv_bind(anim_json, node));
  u_set(node, "addListener", zxv_bind(anim_listen, node));
  u_set(node, "removeListener", zxv_bind(anim_remove, node));
  u_set(node, "removeAllListeners", zxv_bind(anim_clear, node));
  u_set(node, "hasListeners", zxv_bind(anim_has, node));
  return node;
}

static void anim_finish(zx_value node, int finished) {
  zx_value active = u_get(node, "active");
  if (!u_is_object(active)) {
    return;
  }
  u_set(node, "active", zxv_undefined());
  zx_value fn = u_get(active, "callback"),
           complete = u_get(u_get(active, "config"), "onComplete"),
           result = zxv_record("finished", zxv_boolean(finished));
  if (u_is_function(complete)) {
    zxv_call1(complete, result);
  }
  if (u_is_function(fn)) {
    zxv_call1(fn, result);
  }
}

static void anim_catch_up(zx_value node);

static zx_value anim_set(zx_value input) {
  if (u_is_undefined(input)) {
    zxv_throw(
        zxv_error(zxv_string("AnimatedValue: Attempting to set value to undefined")));
  }
  return input;
}

static void anim_untrack(zx_value node) {
  zx_value tracking = u_get(node, "tracking");
  u_set(node, "tracking", zxv_undefined());
  for (size_t i = 0; i < u_length(tracking); i++) {
    zx_value entry = u_at(tracking, i);
    zxv_method1(u_get(entry, "node"), "removeListener", u_get(entry, "id"));
  }
}

/* Only a new value reaches listeners. An offset shows with the next one. */
static zx_value anim_change(zx_value binding, zx_value args) {
  zx_value node = u_get(binding, "node"), op = u_get(binding, "op"),
           input = u_at(args, 0), keys = anim_channels(node);
  int stop = u_is(op, "stopAnimation"), reset = u_is(op, "resetAnimation"),
      set = u_is(op, "setValue"), offset = u_is(op, "setOffset");
  if (u_length(keys)) {
    zx_value parts = set || offset ? anim_components(node, input) : zxv_undefined();
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value key = u_at(keys, i), change = zxv_get(zxv_get(node, key), op);
      if (set || offset) {
        zxv_call1(change, zxv_get(parts, key));
      } else {
        zxv_call0(change);
      }
    }
    if (set && u_is_object(u_get(node, "r"))) {
      anim_tell(node, zxv_record("value", anim_read(node)));
    }
    if ((stop || reset) && u_is_function(input)) {
      zxv_call1(input, anim_read(node));
    }
    return zxv_undefined();
  }
  if (set) {
    anim_set(input);
    anim_finish(node, 0);
    u_set(node, "base", input);
    anim_notify(node);
  } else if (offset) {
    u_set(node, "offset", input);
  } else if (stop || reset) {
    anim_untrack(node);
    anim_catch_up(node);
    anim_finish(node, 0);
    if (u_is_function(input)) {
      zxv_call1(input, anim_read(node));
    }
    if (reset) {
      u_set(node, "base", u_get(node, "initial"));
    }
  } else {
    zx_value sum = anim_read(node);
    int flatten_value = u_is(op, "flattenOffset");
    u_set(node, "base", flatten_value ? sum : zxv_number(0));
    u_set(node, "offset", flatten_value ? zxv_number(0) : sum);
  }
  return zxv_undefined();
}

static zx_value anim_layout(zx_value node, zx_value args) {
  (void)args;
  return zxv_record("left", u_get(node, "x"), "top", u_get(node, "y"));
}

static zx_value anim_translate(zx_value node, zx_value args) {
  (void)args;
  return zxv_list(zxv_record("translateX", u_get(node, "x")),
                  zxv_record("translateY", u_get(node, "y")));
}

static zx_value anim_value(zx_value initial) {
  anim_set(initial);
  zx_value node =
      zxv_record("base", initial, "initial", initial, "offset", zxv_number(0),
                 "listeners", zxv_array(), "serial", zxv_number(0));
  u_set(node, "__getValue", zxv_bind(anim_get, node));
  u_set(node, "interpolate", zxv_bind(anim_interpolate, node));
  const char *ops[] = {"setValue",      "setOffset",     "extractOffset",
                       "flattenOffset", "stopAnimation", "resetAnimation"};
  for (size_t i = 0; i < u_count(ops); i++) {
    u_set(node, ops[i],
          zxv_bind(anim_change, zxv_record("node", node, "op", zxv_string(ops[i]))));
  }
  return of_class(anim_listeners(node), "Value");
}

static zx_value anim_xy(zx_value initial) {
  zx_value node = anim_value(zxv_number(0));
  const char *keys[] = {"x", "y"};
  for (size_t i = 0; i < 2; i++) {
    zx_value channel = u_is_object(initial) ? u_get(initial, keys[i]) : zxv_number(0);
    u_set(node, keys[i], u_is_object(channel) ? channel : anim_value(channel));
  }
  u_set(node, "getLayout", zxv_bind(anim_layout, node));
  u_set(node, "getTranslateTransform", zxv_bind(anim_translate, node));
  return of_class(node, "ValueXY");
}

static zx_value anim_color(zx_value initial) {
  zx_value node = anim_value(zxv_number(0));
  u_set(node, "r", zxv_object());
  zx_value parts =
      anim_components(node, u_is_undefined(initial) ? zxv_string("black") : initial);
  const char *keys[] = {"r", "g", "b", "a"};
  for (size_t i = 0; i < 4; i++) {
    zx_value channel = u_get(parts, keys[i]);
    u_set(node, keys[i], u_is_object(channel) ? channel : anim_value(channel));
  }
  return of_class(node, "Color");
}

static zx_value anim_hook(zx_value construct, zx_value args) {
  zx_value ref = zxv_call1(anim_ref, zxv_null());
  if (u_is_null(u_get(ref, "current"))) {
    u_set(ref, "current", zxv_call1(construct, u_at(args, 0)));
  }
  return u_get(ref, "current");
}

/* The time from one start of a looping animation to the next. */
static double timing_period(zx_value run) {
  zx_value config = u_get(run, "config");
  return anim_num(config, "duration", 500) + anim_num(config, "delay", 0);
}

/* When a timing ends. A loop without a last round has no end. */
static double timing_length(zx_value run) {
  double rounds = u_num(run, "rounds"), period = timing_period(run);
  return rounds < 0 && period > 0 ? ANIM_IDLE
                                  : anim_num(u_get(run, "config"), "duration", 500) +
                                        fmax(0, rounds - 1) * period;
}

static double timing_at(zx_value run, double elapsed) {
  zx_value config = u_get(run, "config"), curve = u_get(config, "easing");
  double from = u_num(run, "from"), to = u_num(run, "to"),
         duration = anim_num(config, "duration", 500), length = timing_length(run);
  if (elapsed < length && length > duration) {
    elapsed = fmod(elapsed, timing_period(run));
    if (elapsed > duration) {
      return from; /* the delay before the next round */
    }
  }
  double t = elapsed >= duration ? 1 : elapsed / duration;
  if (duration > 0) {
    t = u_is_function(curve)
            ? u_value_number(zxv_call1(curve, zxv_number(t)))
            : (t < 0.5 ? easing_ease(t * 2) / 2 : 1 - easing_ease((1 - t) * 2) / 2);
  }
  return from + t * (to - from);
}

static double decay_at(zx_value run, double elapsed) {
  zx_value config = u_get(run, "config");
  double rate = 1 - anim_num(config, "deceleration", 0.998);
  return u_num(run, "from") +
         u_num(config, "velocity") / rate * (1 - exp(-rate * elapsed));
}

/* Animations with useNativeDriver keep moving on the render thread while the
 * program is busy, on hosts that have one. */
static int anim_ahead_host(void);

static int anim_native(zx_value run) {
  return zxv_truth(u_get(u_get(run, "config"), "useNativeDriver")) && anim_ahead_host();
}

/* Move RUN to ELAPSED milliseconds after its start. */
static void anim_advance(zx_value run, double elapsed) {
  zx_value node = u_get(run, "node"), config = u_get(run, "config"),
           kind = u_get(run, "kind");
  double from = u_num(run, "from"), to = u_num(run, "to"), last = u_num(run, "last"),
         value;
  int done;
  if (elapsed < 0) {
    return;
  }
  if (u_is(kind, "decay")) {
    /* The first step needs a moment to pass. Without it the value looks at rest. */
    if (elapsed - last < 4) {
      return;
    }
    value = decay_at(run, elapsed);
    done = fabs(u_num(run, "value") - value) < 0.1;
    u_number(run, "value", value);
  } else if (u_is(kind, "spring")) {
    double passed = elapsed - last, velocity = 0;
    /* A spring that the window kept moving goes on where it is seen. */
    double time =
        u_num(run, "time") + (passed > 64 && !anim_native(run) ? 64 : passed) / 1000;
    value = to - spring_position(u_get(run, "spring"), to - from, u_num(run, "speed"),
                                 time, &velocity);
    u_number(run, "time", time);
    int over = zxv_truth(u_get(config, "overshootClamping")) &&
               (from < to ? value > to : value < to);
    done = over ||
           (fabs(velocity) <= anim_num(config, "restSpeedThreshold", 0.001) &&
            fabs(to - value) <= anim_num(config, "restDisplacementThreshold", 0.001));
    u_number(run, "velocity", done ? 0 : velocity);
  } else {
    done = elapsed >= timing_length(run);
    value = timing_at(run, elapsed);
  }
  u_number(run, "last", elapsed);
  u_number(node, "base", value);
  anim_notify(node);
  if (!done || !zxv_equal(u_get(node, "active"), run)) {
    return;
  }
  if (u_is(kind, "spring") && value != to) {
    u_number(node, "base", to);
    anim_notify(node);
  }
  if (zxv_equal(u_get(node, "active"), run)) {
    anim_finish(node, 1);
  }
}

#include "native_ahead.h"

/* A value that no mounted view draws still has to reach its end, for example
 * the pause of a sequence. A view takes over as soon as it draws the value. */
static zx_value anim_tick(zx_value run, zx_value ignored) {
  (void)ignored;
  zx_value node = u_get(run, "node");
  u_set(run, "timed", zxv_boolean(0));
  if (!zxv_equal(u_get(node, "active"), run) || u_num(node, "views") > 0) {
    return zxv_undefined();
  }
  anim_advance(run, zxv_now() - u_num(run, "start"));
  if (zxv_equal(u_get(node, "active"), run)) {
    u_set(run, "timed", zxv_boolean(1));
    after_delay(16, anim_tick, run);
  }
  return zxv_undefined();
}

/* As in React Native, a native animation takes along every value that is drawn with
 * its own: from then on they accept no other kind of animation. */
static void anim_make_native(zx_value node) {
  zx_value groups = u_get(node, "groups");
  if (zxv_truth(u_get(node, "native"))) {
    return;
  }
  u_set(node, "native", zxv_boolean(1));
  for (size_t i = 0; i < u_length(groups); i++) {
    zx_value deps = u_at(groups, i);
    for (size_t j = 0; j < u_length(deps); j++) {
      anim_make_native(u_at(deps, j));
    }
  }
}

/* DEPS are drawn by one view, or no longer when JOIN is 0. */
static void anim_group(zx_value deps, int join) {
  int native = 0;
  for (size_t i = 0; i < u_length(deps); i++) {
    zx_value node = u_at(deps, i), groups = u_get(node, "groups"), keep = zxv_array();
    for (size_t j = 0; j < u_length(groups); j++) {
      if (!zxv_equal(u_at(groups, j), deps)) {
        u_push(keep, u_at(groups, j));
      }
    }
    if (join) {
      u_push(keep, deps);
    }
    u_set(node, "groups", keep);
    native |= zxv_truth(u_get(node, "native"));
  }
  for (size_t i = 0; join && native && i < u_length(deps); i++) {
    anim_make_native(u_at(deps, i));
  }
}

static void anim_begin(zx_value animation, zx_value to, zx_value callback) {
  anim_catch_up(u_get(animation, "node"));
  zx_value node = u_get(animation, "node"), config = u_get(animation, "config"),
           kind = u_get(animation, "kind"), before = u_get(node, "active"),
           from = u_get(node, "base"), speed = zxv_number(0);
  if (u_is(kind, "spring")) {
    /* A spring that replaces another one keeps its momentum. */
    speed = u_is_object(before) && u_is(u_get(before, "kind"), "spring")
                ? u_get(before, "velocity")
                : zxv_number(anim_num(config, "velocity", 0));
  }
  anim_finish(node, 0);
  double start = zxv_now() + anim_num(config, "delay", 0);
  zx_value run =
      zxv_record("node", node, "config", config, "kind", kind, "from", from, "to", to,
                 "value", from, "callback", callback, "start", zxv_number(start),
                 "last", zxv_number(0), "time", zxv_number(0), "speed", speed,
                 "velocity", speed, "spring", u_get(animation, "spring"), "rounds",
                 zxv_number(anim_num(animation, "rounds", 1)));
  u_set(node, "active", run);
  if (u_num(node, "views") > 0) {
    anim_advance(run, zxv_now() - start);
  } else {
    anim_tick(run, zxv_undefined());
  }
}

static zx_value anim_follow(zx_value binding, zx_value args) {
  (void)args;
  zx_value animation = u_get(binding, "animation");
  anim_begin(animation, anim_read(u_get(u_get(animation, "config"), "toValue")),
             u_get(binding, "callback"));
  return zxv_undefined();
}

static void anim_roots(zx_value value, zx_value roots);

static zx_value anim_start(zx_value animation, zx_value args) {
  zx_value node = u_get(animation, "node"),
           to = u_get(u_get(animation, "config"), "toValue"), callback = u_at(args, 0);
  if (zxv_truth(u_get(u_get(animation, "config"), "useNativeDriver"))) {
    anim_make_native(node);
  } else if (zxv_truth(u_get(node, "native"))) {
    zxv_throw(zxv_error(zxv_string(
        "Attempting to run JS driven animation on animated node that has been moved to "
        "\"native\" earlier by starting an animation with `useNativeDriver: true`")));
  }
  anim_untrack(node);
  if (!u_is_object(to)) {
    anim_begin(animation, to, callback);
    return zxv_undefined();
  }
  /* The end is itself an animated value. Start again whenever it moves. */
  zx_value follow = zxv_bind(anim_follow,
                             zxv_record("animation", animation, "callback", callback)),
           roots = zxv_array(), tracking = zxv_array();
  anim_roots(to, roots);
  for (size_t i = 0; i < u_length(roots); i++) {
    zx_value root = u_at(roots, i);
    u_push(tracking,
           zxv_record("node", root, "id", zxv_method1(root, "addListener", follow)));
  }
  u_set(node, "tracking", tracking);
  return zxv_call0(follow);
}

/* React Native repeats one native animation without a call to the program for each
 * round. A spring or a decay ends when it rests, so the program starts it again. */
static zx_value anim_start_loop(zx_value binding, zx_value args) {
  zx_value animation = u_get(binding, "animation"), callback = u_at(args, 1);
  double rounds = anim_num(args, "0", -1);
  if (!u_is(u_get(animation, "kind"), "timing")) {
    zx_value owner = zxv_record("kind", zxv_string("loop"), "items",
                                zxv_list(u_get(binding, "driver")), "options",
                                zxv_record("iterations", zxv_number(rounds)), "count",
                                zxv_number(0));
    return loop_next(zxv_record("owner", owner, "callback", callback),
                     zxv_list(motion_finished()));
  }
  return anim_start(zxv_record("node", u_get(animation, "node"), "config",
                               u_get(animation, "config"), "kind",
                               u_get(animation, "kind"), "rounds", zxv_number(rounds)),
                    zxv_list(callback));
}

static zx_value anim_is_native(zx_value config, zx_value args) {
  (void)args;
  return zxv_boolean(zxv_truth(u_get(config, "useNativeDriver")));
}

static zx_value anim_driver(zx_value kind, zx_value args) {
  zx_value node = u_at(args, 0), config = u_at(args, 1), keys = anim_channels(node);
  if (u_length(keys)) {
    /* Each channel runs alone, with its own part of the settings. */
    zx_value parts = zxv_array(), names = zxv_keys(config);
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value key = u_at(keys, i), own = zxv_object();
      for (size_t j = 0; j < u_length(names); j++) {
        zx_value name = u_at(names, j), value = zxv_get(config, name);
        if (u_is(name, "toValue")) {
          value = anim_node(value) && u_is_undefined(zxv_get(value, key))
                      ? value
                      : zxv_get(anim_node(value) ? value : anim_components(node, value),
                                key);
        } else if (u_is_object(value) && !u_is_undefined(zxv_get(value, key))) {
          value = zxv_get(value, key);
        }
        zxv_set(own, name, value);
      }
      u_push(parts, anim_driver(kind, zxv_list(zxv_get(node, key), own)));
    }
    return motion_group(zxv_string("parallel"),
                        zxv_list(parts, zxv_record("stopTogether", zxv_boolean(0))));
  }
  zx_value animation = zxv_record("node", node, "config", config, "kind", kind);
  if (u_is(kind, "spring")) {
    u_set(animation, "spring", spring_constants(config));
  }
  zx_value driver =
      zxv_record("start", zxv_bind(anim_start, animation), "stop",
                 u_get(node, "stopAnimation"), "reset", u_get(node, "resetAnimation"),
                 "_isUsingNativeDriver", zxv_bind(anim_is_native, config));
  u_set(
      driver, "_startNativeLoop",
      zxv_bind(anim_start_loop, zxv_record("animation", animation, "driver", driver)));
  return driver;
}

static zx_value anim_redraw(zx_value setter, zx_value args) {
  (void)args;
  return zxv_call1(setter, zxv_object());
}

/* Count the mounted views that draw NODE. */
static void anim_drawn(zx_value node, double change) {
  u_number(node, "views", u_num(node, "views") + change);
  zx_value run = u_get(node, "active");
  if (change < 0 && !u_num(node, "views") && u_is_object(run) &&
      !zxv_truth(u_get(run, "timed"))) {
    anim_tick(run, zxv_undefined());
  }
}

static zx_value anim_unsubscribe(zx_value binding, zx_value args) {
  (void)args;
  zx_value entries = u_get(binding, "entries"), deps = u_get(binding, "deps");
  anim_group(u_get(binding, "all"), 0);
  for (size_t i = 0; i < u_length(entries); i++) {
    zx_value entry = u_at(entries, i);
    zxv_call1(u_get(entry, "remove"), u_get(entry, "id"));
  }
  for (size_t i = 0; i < u_length(deps); i++) {
    anim_drawn(u_at(deps, i), -1);
  }
  return zxv_undefined();
}

/* A platform view draws its values itself. Any other component renders again
 * with the new values. */
static zx_value anim_subscribe(zx_value binding, zx_value args) {
  (void)args;
  zx_value deps = u_get(binding, "deps"), set = u_get(binding, "set"),
           entries = zxv_array();
  anim_group(deps, 1);
  if (!u_is_function(set)) {
    for (size_t i = 0; i < u_length(deps); i++) {
      anim_drawn(u_at(deps, i), 1);
    }
    return zxv_bind(anim_unsubscribe, zxv_record("deps", deps, "all", deps));
  }
  zx_value fn = zxv_bind(anim_redraw, set);
  for (size_t i = 0; i < u_length(deps); i++) {
    zx_value node = u_at(deps, i), id = zxv_call1(u_get(node, "addListener"), fn);
    u_push(entries, zxv_record("remove", u_get(node, "removeListener"), "id", id));
  }
  return zxv_bind(anim_unsubscribe, zxv_record("entries", entries, "all", deps));
}

/* The plain values that VALUE is made of. Those are the ones that move. */
static void anim_roots(zx_value value, zx_value roots) {
  zx_value keys = anim_node(value) ? anim_channels(value) : zxv_undefined();
  if (!anim_node(value)) {
    return;
  }
  for (size_t i = 0; i < u_length(keys); i++) {
    anim_roots(zxv_get(value, u_at(keys, i)), roots);
  }
  if (anim_node(u_get(value, "parent"))) {
    anim_roots(u_get(value, "parent"), roots);
    anim_roots(u_get(value, "other"), roots);
  } else if (!u_length(keys) && u_is_undefined(u_get(value, "kind")) &&
             u_value_number(zxv_method1(roots, "indexOf", value)) < 0) {
    u_push(roots, value);
  }
}

static zx_value anim_resolve(zx_value value, zx_value deps) {
  if (!anim_node(value)) {
    return value;
  }
  anim_roots(value, deps);
  return anim_read(value);
}

/* Read the current values in a style. DEPS collects what they depend on and
 * MOVING, when given, the style entries that hold them. */
static zx_value anim_style(zx_value style, zx_value deps, zx_value moving) {
  zx_value out = zxv_object(), keys = zxv_keys(style);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i), value = zxv_get(style, key), result = value;
    size_t before = u_length(deps);
    int animates = anim_node(value);
    if (u_is(key, "transform") && zxv_is_array(value)) {
      result = zxv_array();
      for (size_t j = 0; j < u_length(value); j++) {
        zx_value item = u_at(value, j), part = zxv_object();
        if (u_is_object(item)) {
          zx_value name = u_at(zxv_keys(item), 0), entry = zxv_get(item, name);
          animates |= anim_node(entry);
          zxv_set(part, name, anim_resolve(entry, deps));
        }
        u_push(result, part);
      }
    } else {
      result = anim_resolve(value, deps);
    }
    zxv_set(out, key, result);
    if ((animates || u_length(deps) > before) && u_is_object(moving)) {
      zxv_set(moving, key, value);
    }
  }
  return out;
}

static double anim_revision(zx_value deps) {
  double sum = 0;
  for (size_t i = 0; i < u_length(deps); i++) {
    sum += u_num(u_at(deps, i), "revision");
  }
  return sum;
}

/* Later declarations win, so the moving entries follow the rendered style. */
static zx_value anim_paint(zx_value view, zx_value args) {
  (void)args;
  zx_value style = anim_style(u_get(view, "moving"), zxv_array(), zxv_undefined());
  native_style(style);
  u_number(view, "drawn", anim_revision(u_get(view, "deps")));
  return zxv_concat(u_get(view, "style"), ranked_style_text(style, zxv_keys(style)));
}

/* Advance NODE on the display clock. The result is the time of its next change:
 * TIME while it moves, later during a delay or an unchanging stretch. */
static double anim_step(zx_value node, double time) {
  zx_value run = u_get(node, "active");
  if (!u_is_object(run)) {
    return ANIM_IDLE;
  }
  if (!zxv_is_number(u_get(run, "origin"))) {
    u_number(run, "origin", time - (zxv_now() - u_num(run, "start")));
  }
  double origin = u_num(run, "origin");
  anim_advance(run, time - origin);
  if (!zxv_equal(u_get(node, "active"), run)) {
    return u_is_object(u_get(node, "active")) ? time : ANIM_IDLE;
  }
  if (time < origin) {
    return origin;
  }
  /* No easing moves a value that ends where it starts. */
  int still = u_is(u_get(run, "kind"), "timing") &&
              zxv_equal(u_get(run, "from"), u_get(run, "to"));
  return still ? origin + timing_length(run) : time;
}

/* The transform and opacity of a view, or undefined if anything else moves. */
static zx_value anim_place(zx_value view) {
  zx_value moving = u_get(view, "moving"), keys = zxv_keys(moving);
  for (size_t i = 0; i < u_length(keys); i++) {
    if (!u_is(u_at(keys, i), "transform") && !u_is(u_at(keys, i), "opacity")) {
      return zxv_undefined();
    }
  }
  zx_value style = anim_style(moving, zxv_array(), zxv_undefined());
  native_style(style);
  zx_value opacity = u_get(style, "opacity");
  return u_is_undefined(opacity) || zxv_is_number(opacity) ? style : zxv_undefined();
}

#include "native_ahead_view.h"

/* Moving and fading need no layout. The runtime applies them to the drawn view. */
static zx_value anim_move(zx_value view, double time) {
  zx_value style = anim_place(view);
  if (u_is_undefined(style)) {
    return zxv_record("bindings", zxv_boolean(1));
  }
  anim_ahead(view, style, time, 0);
  u_number(view, "drawn", anim_revision(u_get(view, "deps")));
  return style;
}

static zx_value anim_frame(zx_value view, zx_value args) {
  zx_value deps = u_get(view, "deps"), updates = zxv_call0(react_updates);
  double time = u_at_number(args, 0), next = ANIM_IDLE;
  anim_time = time;
  for (size_t i = 0; i < u_length(deps); i++) {
    next = u_min(next, anim_step(u_at(deps, i), time));
  }
  /* A listener or an end callback may have changed component state. */
  if (!zxv_equal(updates, zxv_call0(react_updates))) {
    return zxv_boolean(1);
  }
  /* The window may show a view further on than its value is. */
  if (anim_revision(deps) != u_num(view, "drawn") || anim_ahead_over(view)) {
    return anim_move(view, time);
  }
  return next > time ? zxv_record("nextFrame", zxv_number(next)) : zxv_boolean(0);
}

/* The drawn view moves. A component in between hands the values on, see taken_over. */
static void anim_attach(zx_value view, zx_value node) {
  zx_value attrs = u_get(node, "props"), base = u_get(attrs, "style");
  if (!zxv_is_string(u_get(node, "tag"))) {
    u_set(attrs, "movingView", view);
    return;
  }
  u_set(view, "style", zxv_is_string(base) ? base : zxv_string(""));
  u_set(attrs, "style", zxv_bind(anim_paint, view));
  u_set(attrs, "onFrame", zxv_bind(anim_frame, view));
  anim_ahead(view, attrs, anim_time, 1);
}

static zx_value moves_on(zx_value render, zx_value args) {
  zx_value node = zxv_call(render, args), view = u_get(u_at(args, 0), "movingView");
  if (u_is_object(view)) {
    anim_attach(view, node);
  }
  return node;
}

/* A component that a view, text, picture or scroll view may become with some of its
 * properties. */
static zx_value taken_over(zx_value render) {
  return zxv_call1(wrap_component, zxv_bind(moves_on, render));
}

static zx_value anim_render(zx_value target, zx_value args) {
  zx_value component = u_get(target, "component"), props = zxv_object(),
           deps = zxv_array(), moving = zxv_object(), style = zxv_object(),
           redraw = zxv_array();
  int host = zxv_truth(u_get(target, "host"));
  merge(props, u_at(args, 0));
  merge(style, u_read(props, "style"));
  u_set(props, "style", anim_style(style, host ? deps : redraw, moving));
  if (weak_style(moving)) {
    /* The moving entries are painted last. Paint the ones that beat them too. */
    merge(moving, style);
  }
  zx_value keys = zxv_keys(props);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i);
    if (!u_is(key, "style")) {
      zxv_set(props, key, anim_resolve(zxv_get(props, key), redraw));
    }
  }
  zx_value state = zxv_call1(state_hook, zxv_null());
  zxv_call2(system_effect, zxv_bind(anim_subscribe, zxv_record("deps", deps)), deps);
  zxv_call2(system_effect,
            zxv_bind(anim_subscribe, zxv_record("deps", redraw, "set", u_at(state, 1))),
            redraw);
  zx_value node = zxv_call1(component, props);
  if (u_length(deps)) {
    anim_attach(zxv_record("deps", deps, "moving", moving), node);
  }
  return node;
}

static zx_value anim_component(zx_value component) {
  int host = u_value_number(zxv_method1(anim_hosts, "indexOf", component)) >= 0;
  return zxv_call1(wrap_component,
                   zxv_bind(anim_render, zxv_record("component", component, "host",
                                                    zxv_boolean(host))));
}

static zx_value animated(void) {
  zx_value api = zxv_record("Value", optional_args(zxv_callback(anim_value)), "ValueXY",
                            optional_args(zxv_callback(anim_xy)), "Color",
                            optional_args(zxv_callback(anim_color)),
                            "createAnimatedComponent", zxv_callback(anim_component),
                            "timing", zxv_bind(anim_driver, zxv_string("timing")),
                            "spring", zxv_bind(anim_driver, zxv_string("spring")),
                            "decay", zxv_bind(anim_driver, zxv_string("decay")));
  const char *names[] = {"View", "Text", "Image", "ScrollView"};
  for (size_t i = 0; i < u_count(names); i++) {
    u_set(api, names[i], anim_component(u_at(anim_hosts, i)));
  }
  const char *kinds[] = {"add",    "subtract", "multiply",
                         "divide", "modulo",   "diffClamp"};
  for (size_t i = 0; i < u_count(kinds); i++) {
    u_set(api, kinds[i], zxv_bind(anim_combine, zxv_string(kinds[i])));
  }
  return api;
}
