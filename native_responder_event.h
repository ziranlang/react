/* What a responder callback receives, after React Native's ResponderEvent. The views
 * asked for a contact share one event, and every other callback gets one of its own. */

/* Where each finger began, was before and is now. All events show the same record. */
static zx_value touch_history;

static void touch_moved(zx_value track, zx_value touch, zx_value time) {
  static const char *const fields[][2] = {{"previousPageX", "currentPageX"},
                                          {"previousPageY", "currentPageY"},
                                          {"previousTimeStamp", "currentTimeStamp"}};
  for (size_t i = 0; i < u_count(fields); i++) {
    u_set(track, fields[i][0], u_get(track, fields[i][1]));
  }
  u_set(track, "currentPageX", u_get(touch, "pageX"));
  u_set(track, "currentPageY", u_get(touch, "pageY"));
  u_set(track, "currentTimeStamp", time);
}

static void touch_began(zx_value track, zx_value touch, zx_value time) {
  static const char *const phases[] = {"start", "previous", "current"};
  for (size_t i = 0; i < u_count(phases); i++) {
    zx_value phase = zxv_string(phases[i]);
    zxv_set(track, u_suffix(phase, "PageX"), u_get(touch, "pageX"));
    zxv_set(track, u_suffix(phase, "PageY"), u_get(touch, "pageY"));
    zxv_set(track, u_suffix(phase, "TimeStamp"), time);
  }
}

static void record_touches(zx_value packet, int start, int move) {
  enum { MOST_FINGERS = 32 };

  zx_value data = u_get(packet, "nativeEvent"), changed = u_get(data, "changedTouches"),
           touches = u_get(data, "touches"), bank = u_get(touch_history, "touchBank");
  for (size_t i = 0; i < u_length(changed); i++) {
    zx_value touch = u_at(changed, i), time = u_get(touch, "timestamp");
    double id = u_num(touch, "identifier");
    if (!(id >= 0 && id < MOST_FINGERS)) {
      continue;
    }
    while (u_length(bank) <= (size_t)id) {
      u_push(bank, zxv_undefined());
    }
    zx_value track = u_at(bank, (size_t)id);
    if (start && !u_is_object(track)) {
      track = zxv_object();
      zxv_set(bank, zxv_number(id), track);
    }
    if (!u_is_object(track)) {
      continue;
    }
    if (start) {
      touch_began(track, touch, time);
    } else {
      touch_moved(track, touch, time);
    }
    u_set(track, "touchActive", zxv_boolean(start || move));
    u_set(touch_history, "mostRecentTimeStamp", time);
  }
  if (move) {
    return;
  }
  u_number(touch_history, "numberActiveTouches", u_length(touches));
  if (u_length(touches) == 1) {
    u_set(touch_history, "indexOfSingleActiveTouch",
          u_get(u_at(touches, 0), "identifier"));
  }
}

/* The native events behind a callback. */
static zx_value responder_dependencies(const char *name) {
  if (!strcmp(name, "onResponderEnd") || !strcmp(name, "onResponderRelease")) {
    return zxv_list(zxv_string("topTouchCancel"), zxv_string("topTouchEnd"));
  }
  return !strcmp(name, "onResponderStart")  ? zxv_list(zxv_string("topTouchStart"))
         : !strcmp(name, "onResponderMove") ? zxv_list(zxv_string("topTouchMove"))
                                            : zxv_array();
}

static zx_value responder_made(zx_value packet, zx_value type, zx_value config,
                               int bubbles) {
  zx_value event = zxv_record(
      "nativeEvent", u_get(packet, "nativeEvent"), "type", type, "dispatchConfig",
      config, "bubbles", zxv_boolean(bubbles), "eventPhase", zxv_number(0), "isTrusted",
      zxv_boolean(0), "cancelable", zxv_boolean(1), "defaultPrevented", zxv_boolean(0),
      "cancelBubble", zxv_boolean(0), "timeStamp", zxv_number(zxv_now()),
      "touchHistory", touch_history);
  zxv_set_prototype(event, native_event_prototype);
  return event_from(event, u_get(packet, "source"));
}

/* The event of PACKET for the callback NAME. */
static zx_value responder_told(zx_value packet, const char *name) {
  if (strncmp(name, "onResponder", 11)) {
    zx_value asked = u_get(packet, "asked");
    if (!u_is_object(asked)) {
      int start = !strncmp(name, "onStart", 7);
      zx_value bubbled =
          zxv_string(start ? "onStartShouldSetResponder" : "onMoveShouldSetResponder");
      asked = responder_made(
          packet,
          zxv_string(start ? "startShouldSetResponder" : "moveShouldSetResponder"),
          zxv_record(
              "phasedRegistrationNames",
              zxv_record("bubbled", bubbled, "captured", u_suffix(bubbled, "Capture")),
              "dependencies",
              zxv_list(zxv_string(start ? "topTouchStart" : "topTouchMove"))),
          1);
      u_set(packet, "asked", asked);
    }
    return event_from(asked, u_get(packet, "source"));
  }
  zx_value type = zxv_concat(zxv_string("r"), zxv_string(name + 3));
  return responder_made(packet, type,
                        zxv_record("registrationName", zxv_string(name), "dependencies",
                                   responder_dependencies(name)),
                        0);
}

static void install_touch_history(void) {
  touch_history = zxv_record("touchBank", zxv_array(), "numberActiveTouches",
                             zxv_number(0), "indexOfSingleActiveTouch", zxv_number(-1),
                             "mostRecentTimeStamp", zxv_number(0));
}
