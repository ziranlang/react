/* What the window is told about an animation with useNativeDriver. */

static zx_value ahead_host;

/* The time of the latest display frame. */
static double anim_time;

static double anim_owners;

static int anim_ahead_host(void) {
  if (u_is_undefined(ahead_host)) {
    ahead_host = zxv_boolean(u_is(host_answer(zxv_string("ahead")), "1"));
  }
  return zxv_truth(ahead_host);
}

/* The number of NODE among the animated values, as the window knows it. */
static double anim_owner(zx_value node) {
  if (!zxv_is_number(u_get(node, "owner"))) {
    u_number(node, "owner", anim_owners);
    anim_owners = fmod(anim_owners + 1, 48);
  }
  return u_num(node, "owner");
}

/* An animation is about to end early. Take its value from this moment, not from the
 * last frame, and let the window move its view no further. */
static void anim_catch_up(zx_value node) {
  zx_value run = u_get(node, "active");
  if (!u_is_object(run) || !zxv_is_number(u_get(run, "origin")) || !anim_native(run)) {
    return;
  }
  zx_value request =
      zxv_concat(zxv_string("hold:"), zxv_to_string(zxv_number(anim_owner(node))));
  zx_value held = u_get(zxv_json_parse_safe(host_answer(request)), "value");
  if (!zxv_is_number(held)) {
    return;
  }
  double elapsed = u_value_number(held) - u_num(run, "origin");
  if (elapsed <= u_num(run, "last")) {
    return;
  }
  anim_advance(run, elapsed);
}

/* The value of RUN at a later moment, without changing anything. */
static double anim_value_at(zx_value run, double elapsed) {
  zx_value kind = u_get(run, "kind"), config = u_get(run, "config");
  double from = u_num(run, "from"), to = u_num(run, "to");
  if (elapsed <= 0) {
    return u_num(u_get(run, "node"), "base");
  }
  if (u_is(kind, "decay")) {
    /* It ends with the first frame that moves it by less than a tenth. */
    double rate = 1 - anim_num(config, "deceleration", 0.998),
           reach = fabs(u_num(config, "velocity")) / rate * (exp(16 * rate) - 1) / 0.1,
           end = reach > 1 ? log(reach) / rate : 0;
    return decay_at(run, elapsed < end ? elapsed : end);
  }
  if (u_is(kind, "spring")) {
    double velocity = 0,
           time = u_num(run, "time") + (elapsed - u_num(run, "last")) / 1000,
           value = to - spring_position(u_get(run, "spring"), to - from,
                                        u_num(run, "speed"), time, &velocity);
    int over = zxv_truth(u_get(config, "overshootClamping")) &&
               (from < to ? value > to : value < to);
    return over ? to : value;
  }
  return timing_at(run, elapsed);
}
