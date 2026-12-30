/* Interpolated and combined animation values, by React Native's rules. A derived
 * value reads its parents each time and never owns a number itself. */
#include <stdlib.h>

static zx_value anim_interpolate(zx_value node, zx_value args);
static zx_value anim_read(zx_value v);

/* Where React Native's number pattern matches at TEXT, its length. */
static size_t range_number(const char *text) {
  size_t i = text[0] == '+' || text[0] == '-', digits = 0;
  while (text[i] >= '0' && text[i] <= '9') {
    i++;
    digits++;
  }
  if (text[i] == '.' && (digits || (text[i + 1] >= '0' && text[i + 1] <= '9'))) {
    i++;
    while (text[i] >= '0' && text[i] <= '9') {
      i++;
      digits++;
    }
  }
  if (!digits) {
    return 0;
  }
  if (text[i] == 'e' || text[i] == 'E') {
    size_t end = i + 1 + (text[i + 1] == '+' || text[i + 1] == '-');
    if (text[end] >= '0' && text[end] <= '9') {
      while (text[end] >= '0' && text[end] <= '9') {
        end++;
      }
      i = end;
    }
  }
  return i;
}

/* Split "10px 2deg" into its numbers and the text around them. */
static zx_value range_parts(zx_value value) {
  zx_value parts = zxv_array(), rgba = color_rgba(value);
  if (zxv_is_number(rgba)) {
    double n = u_value_number(rgba);
    u_push(parts, zxv_number(color_byte(n, 16777216)));
    u_push(parts, zxv_number(color_byte(n, 65536)));
    u_push(parts, zxv_number(color_byte(n, 256)));
    u_push(parts, zxv_number(color_byte(n, 1) / 255));
    return zxv_record("color", zxv_boolean(1), "parts", parts);
  }
  char *text = zxv_utf8(value);
  size_t start = 0, i = 0;
  int numbers = 0;
  while (text[i]) {
    size_t length = range_number(text + i);
    if (!length) {
      i++;
      continue;
    }
    if (i > start) {
      u_push(parts, zxv_string_from_utf8(text + start, (unsigned)(i - start)));
    }
    u_push(parts, zxv_number(strtod(text + i, NULL)));
    numbers = 1;
    i += length;
    start = i;
  }
  if (i > start) {
    u_push(parts, zxv_string_from_utf8(text + start, (unsigned)(i - start)));
  }
  free(text);
  if (!numbers) {
    zxv_throw(zxv_error(
        zxv_string("outputRange must contain color or value with numeric component")));
  }
  return zxv_record("color", zxv_boolean(0), "parts", parts);
}

static double range_value(zx_value config, double x, zx_value outs) {
  zx_value ins = u_get(config, "inputRange"), ease = u_get(config, "easing");
  size_t i = 0;
  while (i + 2 < u_length(ins) && x > u_at_number(ins, i + 1)) {
    i++;
  }
  double a = u_at_number(ins, i), b = u_at_number(ins, i + 1),
         from = u_at_number(outs, i), to = u_at_number(outs, i + 1), t = x;
  if (x < a || x > b) {
    zx_value mode = u_get(config, x < a ? "extrapolateLeft" : "extrapolateRight");
    if (u_is_undefined(mode)) {
      mode = u_get(config, "extrapolate");
    }
    if (u_is(mode, "identity")) {
      return x;
    }
    if (u_is(mode, "clamp")) {
      t = x < a ? a : b;
    }
  }
  if (from == to) {
    return from;
  }
  if (a == b) {
    return x <= a ? from : to;
  }
  t = a == -INFINITY ? -t : b == INFINITY ? t - a : (t - a) / (b - a);
  if (u_is_function(ease)) {
    t = u_value_number(zxv_call1(ease, zxv_number(t)));
  }
  return from == -INFINITY ? -t : to == INFINITY ? t + from : t * (to - from) + from;
}

static zx_value anim_range(zx_value state, zx_value args) {
  (void)args;
  zx_value config = u_get(state, "config"), input = anim_read(u_get(state, "parent")),
           channels = u_get(state, "channels"), parts = u_get(state, "parts");
  if (!zxv_is_number(input)) {
    zxv_throw(
        zxv_error(zxv_string("Cannot interpolate an input which is not a number")));
  }
  double x = u_value_number(input);
  if (u_is_undefined(channels)) {
    return zxv_number(range_value(config, x, u_get(config, "outputRange")));
  }
  if (zxv_truth(u_get(state, "color"))) {
    double rgba[4];
    for (size_t i = 0; i < 4; i++) {
      double value = range_value(config, x, u_at(channels, i));
      rgba[i] = i < 3 ? value : floor(value * 1000 + 0.5) / 1000;
    }
    return rgba_text(rgba[0], rgba[1], rgba[2], rgba[3]);
  }
  zx_value text = zxv_string("");
  size_t channel = 0;
  for (size_t i = 0; i < u_length(parts); i++) {
    zx_value part = u_at(parts, i);
    if (zxv_is_number(part)) {
      part =
          zxv_to_string(zxv_number(range_value(config, x, u_at(channels, channel++))));
    }
    text = zxv_concat(text, part);
  }
  return text;
}

/* One numeric output range for each number in the strings. */
static void range_strings(zx_value state, zx_value outs) {
  zx_value first = range_parts(u_at(outs, 0)), color = u_get(first, "color"),
           parts = u_get(first, "parts"), channels = zxv_array();
  for (size_t i = 0; i < u_length(outs); i++) {
    zx_value entry = i ? range_parts(u_at(outs, i)) : first,
             own = u_get(entry, "parts");
    if (!zxv_equal(u_get(entry, "color"), color)) {
      zxv_throw(zxv_error(zxv_string("All elements of output range should either be a "
                                     "color or a string with numeric components")));
    }
    if (u_length(own) != u_length(parts)) {
      zxv_throw(zxv_error(zxv_string(
          "All elements of output range should have the same number of components")));
    }
    size_t channel = 0;
    for (size_t j = 0; j < u_length(own); j++) {
      zx_value part = u_at(own, j);
      if (!zxv_is_number(part)) {
        if (!zxv_equal(part, u_at(parts, j))) {
          zxv_throw(zxv_error(zxv_string("All elements of output range should have the "
                                         "same non-numeric components")));
        }
        continue;
      }
      if (channel >= u_length(channels)) {
        u_push(channels, zxv_array());
      }
      u_push(u_at(channels, channel++), part);
    }
  }
  u_set(state, "color", color);
  u_set(state, "parts", parts);
  u_set(state, "channels", channels);
}

static zx_value range_message(const char *name, const char *message) {
  return zxv_error(zxv_concat(zxv_string(name), zxv_string(message)));
}

static void range_check(const char *name, zx_value range) {
  if (u_length(range) < 2) {
    zxv_throw(range_message(name, " must have at least 2 elements"));
  }
  if (u_length(range) == 2 && zxv_equal(u_at(range, 0), zxv_number(-INFINITY)) &&
      zxv_equal(u_at(range, 1), zxv_number(INFINITY))) {
    zxv_throw(
        range_message(name, " cannot be ]-infinity;+infinity[ -Infinity,Infinity"));
  }
}

/* Listeners on a derived value are kept, but only a parent sends changes. */
static zx_value derived_node(zx_value node) {
  u_set(node, "listeners", zxv_array());
  u_number(node, "serial", 0);
  u_set(node, "interpolate", zxv_bind(anim_interpolate, node));
  anim_listeners(node);
  return node;
}

static zx_value anim_interpolate(zx_value node, zx_value args) {
  zx_value config = u_at(args, 0), ins = u_get(config, "inputRange"),
           outs = u_get(config, "outputRange");
  range_check("outputRange", outs);
  range_check("inputRange", ins);
  for (size_t i = 1; i < u_length(ins); i++) {
    if (!(u_at_number(ins, i) >= u_at_number(ins, i - 1))) {
      zxv_throw(zxv_error(
          zxv_concat(zxv_string("inputRange must be monotonically non-decreasing "),
                     zxv_method1(ins, "join", zxv_string(",")))));
    }
  }
  if (u_length(ins) != u_length(outs)) {
    zx_value text = zxv_concat(zxv_string("inputRange ("),
                               zxv_to_string(zxv_number(u_length(ins))));
    text = zxv_concat(u_suffix(text, ") and outputRange ("),
                      zxv_to_string(zxv_number(u_length(outs))));
    zxv_throw(zxv_error(u_suffix(text, ") must have the same length")));
  }
  zx_value result = zxv_record("parent", node, "config", config);
  if (zxv_is_string(u_at(outs, 0))) {
    range_strings(result, outs);
  }
  u_set(result, "__getValue", zxv_bind(anim_range, result));
  return of_class(derived_node(result), "Interpolation");
}

static zx_value anim_combined(zx_value node, zx_value args) {
  (void)args;
  zx_value kind = u_get(node, "kind");
  double a = u_value_number(anim_read(u_get(node, "parent"))), b;
  if (u_is(kind, "diffClamp")) {
    double value = u_num(node, "value") + a - u_num(node, "last"),
           low = u_num(node, "min"), high = u_num(node, "max");
    value = value < low ? low : value;
    value = value > high ? high : value;
    u_number(node, "last", a);
    u_number(node, "value", value);
    return zxv_number(value);
  }
  b = u_value_number(anim_read(u_get(node, "other")));
  if (u_is(kind, "modulo")) {
    return zxv_number(fmod(fmod(a, b) + b, b));
  }
  if (u_is(kind, "divide")) {
    return zxv_number(b == 0 ? 0 : a / b);
  }
  return zxv_number(u_is(kind, "add") ? a + b : u_is(kind, "subtract") ? a - b : a * b);
}

static zx_value anim_combine(zx_value kind, zx_value args) {
  zx_value node =
      zxv_record("kind", kind, "parent", u_at(args, 0), "other", u_at(args, 1));
  if (u_is(kind, "diffClamp")) {
    zx_value start = anim_read(u_at(args, 0));
    u_set(node, "min", u_at(args, 1));
    u_set(node, "max", u_at(args, 2));
    u_set(node, "other", zxv_undefined());
    u_set(node, "value", start);
    u_set(node, "last", start);
  }
  u_set(node, "__getValue", zxv_bind(anim_combined, node));
  return derived_node(node);
}

/* React Native's damped oscillator: tension with friction, bounciness with speed or
 * plain physical constants. */
static double spring_friction(double x) {
  if (x <= 18) {
    return 0.0007 * x * x * x - 0.031 * x * x + 0.64 * x + 1.28;
  }
  if (x <= 44) {
    return 0.000044 * x * x * x - 0.006 * x * x + 0.36 * x + 2;
  }
  return 0.00000045 * x * x * x - 0.000332 * x * x + 0.1078 * x + 5.84;
}

static int spring_given(zx_value config, const char *a, const char *b, const char *c) {
  return !u_is_undefined(u_get(config, a)) || !u_is_undefined(u_get(config, b)) ||
         (c && !u_is_undefined(u_get(config, c)));
}

static zx_value spring_constants(zx_value config) {
  int physical = spring_given(config, "stiffness", "damping", "mass"),
      bouncy = spring_given(config, "bounciness", "speed", NULL),
      tense = spring_given(config, "tension", "friction", NULL);
  double stiffness, damping, mass = 1;
  if (physical + bouncy + tense > 1) {
    zxv_throw(zxv_error(
        zxv_string("You can define one of bounciness/speed, tension/friction, or "
                   "stiffness/damping/mass, but not more than one")));
  }
  if (physical) {
    stiffness = anim_num(config, "stiffness", 100);
    damping = anim_num(config, "damping", 10);
    mass = anim_num(config, "mass", 1);
  } else {
    double tension = anim_num(config, "tension", 40),
           friction = anim_num(config, "friction", 7);
    if (bouncy) {
      double b = anim_num(config, "bounciness", 8) / 1.7 / 20 * 0.8,
             s = anim_num(config, "speed", 12) / 1.7 / 20, t = 2 * b - b * b;
      tension = 0.5 + s * 199.5;
      friction = t * 0.01 + (1 - t) * spring_friction(tension);
    }
    stiffness = (tension - 30) * 3.62 + 194;
    damping = (friction - 8) * 3 + 25;
  }
  if (!(stiffness > 0)) {
    zxv_throw(zxv_error(zxv_string("Stiffness value must be greater than 0")));
  }
  if (!(damping > 0)) {
    zxv_throw(zxv_error(zxv_string("Damping value must be greater than 0")));
  }
  if (!(mass > 0)) {
    zxv_throw(zxv_error(zxv_string("Mass value must be greater than 0")));
  }
  return zxv_record("stiffness", zxv_number(stiffness), "damping", zxv_number(damping),
                    "mass", zxv_number(mass));
}

/* The distance left to the end after T seconds, and its speed in VELOCITY. */
static double spring_position(zx_value spring, double x0, double speed, double t,
                              double *velocity) {
  double c = u_num(spring, "damping"), m = u_num(spring, "mass"),
         k = u_num(spring, "stiffness"), v0 = -speed, zeta = c / (2 * sqrt(k * m)),
         omega0 = sqrt(k / m);
  if (zeta < 1) {
    double omega1 = omega0 * sqrt(1 - zeta * zeta), envelope = exp(-zeta * omega0 * t),
           lead = v0 + zeta * omega0 * x0, s = sin(omega1 * t), o = cos(omega1 * t);
    *velocity = zeta * omega0 * envelope * (s * lead / omega1 + x0 * o) -
                envelope * (o * lead - omega1 * x0 * s);
    return envelope * (lead / omega1 * s + x0 * o);
  }
  double envelope = exp(-omega0 * t);
  *velocity = envelope * (v0 * (t * omega0 - 1) + t * x0 * (omega0 * omega0));
  return envelope * (x0 + (v0 + omega0 * x0) * t);
}
