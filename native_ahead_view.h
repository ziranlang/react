/* Tell the window where a view will be during the next moments. */
#define AHEAD_WINDOW 250

/* Reading a diffClamp changes it, so it cannot be read for a later time. */
static int anim_stateful(zx_value value) {
  if (!u_is_object(value)) {
    return 0;
  }
  if (zxv_is_array(value)) {
    for (size_t i = 0; i < u_length(value); i++) {
      zx_value item = u_at(value, i);
      if (u_is_object(item) && anim_stateful(zxv_get(item, u_at(zxv_keys(item), 0)))) {
        return 1;
      }
    }
    return 0;
  }
  return u_is(u_get(value, "kind"), "diffClamp") ||
         anim_stateful(u_get(value, "parent")) || anim_stateful(u_get(value, "other"));
}

/* The animations that move VIEW, or undefined if one of them needs the program. */
static zx_value anim_ahead_runs(zx_value view) {
  zx_value deps = u_get(view, "deps"), moving = u_get(view, "moving"),
           keys = zxv_keys(moving), runs = zxv_array();
  for (size_t i = 0; i < u_length(deps); i++) {
    zx_value run = u_get(u_at(deps, i), "active");
    if (!u_is_object(run)) {
      continue;
    }
    if (!zxv_is_number(u_get(run, "origin")) || !anim_native(run)) {
      return zxv_undefined();
    }
    u_push(runs, run);
  }
  for (size_t i = 0; i < u_length(keys); i++) {
    if (anim_stateful(zxv_get(moving, u_at(keys, i)))) {
      return zxv_undefined();
    }
  }
  return u_length(runs) ? runs : zxv_undefined();
}

static int same_runs(zx_value a, zx_value b) {
  if (!u_is_object(a) || u_length(a) != u_length(b)) {
    return 0;
  }
  for (size_t i = 0; i < u_length(a); i++) {
    if (!zxv_equal(u_at(a, i), u_at(b, i))) {
      return 0;
    }
  }
  return 1;
}

/* The window moves a view in straight steps. A short animation bends more. */
static double ahead_step(zx_value runs) {
  double step = 64;
  for (size_t i = 0; i < u_length(runs); i++) {
    zx_value run = u_at(runs, i);
    double duration = u_is(u_get(run, "kind"), "timing")
                          ? anim_num(u_get(run, "config"), "duration", 500)
                          : 1000;
    step = u_min(step, duration <= 500 ? 16 : duration <= 2000 ? 32 : 64);
  }
  return step;
}

/* A looping view jumps back between two rounds: a place just before and just after. */
static double ahead_round(zx_value run, double time) {
  double period = timing_period(run),
         duration = anim_num(u_get(run, "config"), "duration", 500),
         elapsed = time - u_num(run, "origin");
  if (timing_length(run) <= duration || elapsed < 0) {
    return ANIM_IDLE;
  }
  double begin = time - fmod(elapsed, period);
  const double edges[] = {duration - 0.01, duration + 0.01, period,
                          period + duration - 0.01};
  for (int i = 0; i < 4; i++) {
    if (begin + edges[i] > time + 0.005) {
      return begin + edges[i];
    }
  }
  return ANIM_IDLE;
}

/* The next time after TIME to give a place for: a step, or the end of a RUN. */
static double ahead_next(zx_value runs, double time, double step) {
  double next = (floor(time / step) + 1) * step, last = 0;
  for (size_t i = 0; i < u_length(runs); i++) {
    zx_value run = u_at(runs, i);
    double end = ANIM_IDLE;
    if (u_is(u_get(run, "kind"), "timing")) {
      end = u_num(run, "origin") + timing_length(run);
      next = u_min(next, ahead_round(run, time));
    }
    if (end > time) {
      next = u_min(next, end);
    }
    last = fmax(last, end);
  }
  return time < last ? next : ANIM_IDLE;
}

static zx_value ahead_place(zx_value view, zx_value runs, double time) {
  zx_value before = zxv_array();
  for (size_t i = 0; i < u_length(runs); i++) {
    zx_value run = u_at(runs, i), node = u_get(run, "node");
    u_push(before, u_get(node, "base"));
    u_number(node, "base", anim_value_at(run, time - u_num(run, "origin")));
  }
  zx_value place = anim_place(view);
  for (size_t i = 0; i < u_length(runs); i++) {
    u_set(u_get(u_at(runs, i), "node"), "base", u_at(before, i));
  }
  if (!u_is_undefined(place)) {
    u_number(place, "time", time);
  }
  return place;
}

/* Put the places after TIME in OUT: "ahead" has all of them, for a new view or a new
 * animation, and "aheadMore" only those the window does not know yet. */
static void anim_ahead(zx_value view, zx_value out, double time, int all) {
  zx_value runs = anim_ahead_host() ? anim_ahead_runs(view) : zxv_undefined();
  if (u_is_undefined(runs)) {
    u_set(view, "ahead", zxv_undefined());
    return;
  }
  int more = !all && same_runs(u_get(view, "ahead"), runs);
  double at = more ? fmax(time, u_num(view, "aheadTo")) : time, step = ahead_step(runs);
  zx_value places = zxv_array();
  for (;;) {
    double next = ahead_next(runs, at, step);
    if (next >= time + AHEAD_WINDOW + step) {
      break;
    }
    zx_value place = ahead_place(view, runs, next);
    if (u_is_undefined(place)) {
      return;
    }
    u_push(places, place);
    at = next;
  }
  double owners = 0;
  for (size_t i = 0; i < u_length(runs); i++) {
    double bit = pow(2, anim_owner(u_get(u_at(runs, i), "node")));
    owners += fmod(floor(owners / bit), 2) ? 0 : bit;
  }
  u_number(out, "aheadOwners", owners);
  u_set(view, "ahead", runs);
  u_number(view, "aheadTo", at);
  u_set(out, more ? "aheadMore" : "ahead", places);
}

/* Whether the window still moves VIEW although nothing drives it any more. */
static int anim_ahead_over(zx_value view) {
  return u_is_object(u_get(view, "ahead")) && u_is_undefined(anim_ahead_runs(view));
}
