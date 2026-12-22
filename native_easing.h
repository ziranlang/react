/* React Native easing curves take normalized time and may overshoot. */
static double easing_step0(double t) {
  return t > 0 ? 1 : 0;
}

static double easing_step1(double t) {
  return t >= 1 ? 1 : 0;
}

static double easing_linear(double t) {
  return t;
}

static double easing_quad(double t) {
  return t * t;
}

static double easing_cubic(double t) {
  return t * t * t;
}

static double easing_sin(double t) {
  return 1 - cos(t * 1.5707963267948966);
}

static double easing_circle(double t) {
  return 1 - sqrt(1 - t * t);
}

static double easing_exp(double t) {
  return pow(2, 10 * (t - 1));
}

static double easing_bounce(double t) {
  double x = t * 2.75, base = 0;
  if (x >= 2.5) {
    x -= 2.625;
    base = 0.984375;
  } else if (x >= 2) {
    x -= 2.25;
    base = 0.9375;
  } else if (x >= 1) {
    x -= 1.5;
    base = 0.75;
  }
  return base + x * x;
}

static zx_value easing_power_at(zx_value n, zx_value args) {
  return zxv_number(pow(u_at_number(args, 0), u_value_number(n)));
}

static zx_value easing_poly(zx_value n) {
  return zxv_bind(easing_power_at, n);
}

static zx_value easing_back_at(zx_value amount, zx_value args) {
  double t = u_at_number(args, 0),
         s = u_is_undefined(amount) ? 1.70158 : u_value_number(amount);
  return zxv_number(t * t * (t + s * (t - 1)));
}

static zx_value easing_back(zx_value amount) {
  return zxv_bind(easing_back_at, amount);
}

static zx_value easing_elastic_at(zx_value amount, zx_value args) {
  double t = u_at_number(args, 0),
         b = u_is_undefined(amount) ? 1 : u_value_number(amount);
  double envelope = cos(1.5707963267948966 * t);
  return zxv_number(1 -
                    envelope * envelope * envelope * cos(3.141592653589793 * t * b));
}

static zx_value easing_elastic(zx_value amount) {
  return zxv_bind(easing_elastic_at, amount);
}

static double bezier_coordinate(double t, double first, double second) {
  double u = 1 - t;
  return t * (3 * u * (first * u + second * t) + t * t);
}

/* X is monotone even if its derivative vanishes. Bisection avoids division
 * near horizontal endpoints, including the (0,0) and (1,1) control pairs. */
static double easing_curve(double x, double x1, double y1, double x2, double y2) {
  if (x == 0 || x == 1 || (x1 == y1 && x2 == y2)) {
    return x;
  }
  double lo = 0, hi = 1;
  for (int i = 0; i < 26; i++) {
    double mid = (lo + hi) / 2;
    if (bezier_coordinate(mid, x1, x2) < x) {
      lo = mid;
    } else {
      hi = mid;
    }
  }
  return bezier_coordinate((lo + hi) / 2, y1, y2);
}

static double easing_ease(double t) {
  return easing_curve(t, 0.42, 0, 1, 1);
}

static zx_value easing_bezier_at(zx_value controls, zx_value args) {
  return zxv_number(easing_curve(u_at_number(args, 0), u_at_number(controls, 0),
                                 u_at_number(controls, 1), u_at_number(controls, 2),
                                 u_at_number(controls, 3)));
}

static zx_value easing_bezier(double x1, double y1, double x2, double y2) {
  if (!(x1 >= 0 && x1 <= 1 && x2 >= 0 && x2 <= 1)) {
    zxv_throw(zxv_error(zxv_string("Bezier x coordinates must be between 0 and 1")));
    return zxv_undefined();
  }
  return zxv_bind(easing_bezier_at, zxv_list(zxv_number(x1), zxv_number(y1),
                                             zxv_number(x2), zxv_number(y2)));
}

static zx_value easing_in(zx_value fn) {
  return fn;
}

static zx_value easing_out_at(zx_value fn, zx_value args) {
  return zxv_number(
      1 - u_value_number(zxv_call1(fn, zxv_number(1 - u_at_number(args, 0)))));
}

static zx_value easing_out(zx_value fn) {
  return zxv_bind(easing_out_at, fn);
}

static zx_value easing_in_out_at(zx_value fn, zx_value args) {
  double t = u_at_number(args, 0);
  double y = u_value_number(zxv_call1(fn, zxv_number(2 * (t < 0.5 ? t : 1 - t)))) / 2;
  return zxv_number(t < 0.5 ? y : 1 - y);
}

static zx_value easing_in_out(zx_value fn) {
  return zxv_bind(easing_in_out_at, fn);
}

static zx_value easing(void) {
  zx_value curves = zxv_object();
  u_set(curves, "step0", zxv_callback(easing_step0));
  u_set(curves, "step1", zxv_callback(easing_step1));
  u_set(curves, "linear", zxv_callback(easing_linear));
  u_set(curves, "ease", zxv_callback(easing_ease));
  u_set(curves, "quad", zxv_callback(easing_quad));
  u_set(curves, "cubic", zxv_callback(easing_cubic));
  u_set(curves, "sin", zxv_callback(easing_sin));
  u_set(curves, "circle", zxv_callback(easing_circle));
  u_set(curves, "exp", zxv_callback(easing_exp));
  u_set(curves, "bounce", zxv_callback(easing_bounce));
  u_set(curves, "poly", zxv_callback(easing_poly));
  u_set(curves, "back", optional_args(zxv_callback(easing_back)));
  u_set(curves, "elastic", optional_args(zxv_callback(easing_elastic)));
  u_set(curves, "bezier", zxv_callback(easing_bezier));
  u_set(curves, "in", zxv_callback(easing_in));
  u_set(curves, "out", zxv_callback(easing_out));
  u_set(curves, "inOut", zxv_callback(easing_in_out));
  return curves;
}
