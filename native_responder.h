/* One view answers to a contact. After React Native's ResponderEventPlugin: the views
 * around the contact are asked on the way in and on the way out, the first that wants
 * it gets it, and another one can take it over if the first agrees. */
enum { RESPONDS_VIEW, RESPONDS_PRESS, RESPONDS_TEXT, RESPONDS_SWITCH, RESPONDS_SCROLL };

static struct {
  int kind, rank;
} responder;

/* The properties of the responder, or undefined, and the event that all of them see. */
static zx_value responder_props, responder_packet, responder_updates;
/* The attributes of the responder's element, and of the one the host asks. */
static zx_value responder_view, asked_view;
static int responder_asked, responder_blocks;

/* Which functions of a program its component answers itself in React Native. The press
 * of a touchable or a text goes through native_gestures.h. */
static int responder_own(int kind, const char *name) {
  enum { PRESS = 1 << RESPONDS_PRESS, TEXT = 1 << RESPONDS_TEXT };

  enum { SWITCH = 1 << RESPONDS_SWITCH, SCROLL = 1 << RESPONDS_SCROLL };

  static const struct {
    const char *name;
    int kinds;
  } own[] = {{"onResponderGrant", PRESS | TEXT},
             {"onResponderMove", PRESS | TEXT},
             {"onResponderRelease", PRESS | TEXT},
             {"onResponderTerminate", PRESS | TEXT},
             {"onStartShouldSetResponder", PRESS | SWITCH | SCROLL},
             {"onResponderTerminationRequest", PRESS | SWITCH | SCROLL},
             {"onStartShouldSetResponderCapture", SCROLL},
             {"onResponderReject", SCROLL}};

  for (size_t i = 0; i < u_count(own); i++) {
    if (!strcmp(name, own[i].name)) {
      return own[i].kinds >> kind & 1;
    }
  }
  return 0;
}

static zx_value responder_call(int kind, zx_value props, const char *name) {
  if (responder_own(kind, name) || !u_is_function(u_get(props, name))) {
    return zxv_undefined();
  }
  zx_value event = responder_told(responder_packet, name);
  event_views(event, u_get(u_get(responder_packet, "source"), "element"),
              zxv_equal(props, responder_props) ? responder_view : asked_view);
  return call_responder(props, name, event);
}

static int responder_presses(int kind) {
  return kind == RESPONDS_PRESS || kind == RESPONDS_TEXT;
}

static void responder_ends(void) {
  if (responder_presses(responder.kind)) {
    press_cancelled(responder_packet);
  }
  responder_call(responder.kind, responder_props, "onResponderTerminate");
}

static int responder_leaves(void) {
  const char *name = "onResponderTerminationRequest";
  if (!responder_own(responder.kind, name) &&
      u_is_function(u_get(responder_props, name))) {
    return zxv_truth(responder_call(responder.kind, responder_props, name));
  }
  return responder.kind != RESPONDS_SWITCH &&
         !(responder_presses(responder.kind) &&
           zxv_equal(u_get(responder_props, "cancelable"), zxv_boolean(0)));
}

static void responder_takes(int kind, int rank, zx_value props) {
  int blocks =
      zxv_equal(responder_call(kind, props, "onResponderGrant"), zxv_boolean(1));
  if (u_is_object(responder_props)) {
    if (!responder_leaves()) {
      responder_call(kind, props, "onResponderReject");
      return;
    }
    responder_ends();
  }
  responder.kind = kind;
  responder.rank = rank;
  responder_props = props;
  responder_view = asked_view;
  responder_blocks = blocks;
  press_lost |= !responder_presses(kind);
}

static int responder_wants(int kind, zx_value props, int start, int inwards) {
  if (start && !inwards &&
      (kind == RESPONDS_PRESS || kind == RESPONDS_SWITCH ||
       (kind == RESPONDS_TEXT &&
        !u_is_function(u_get(props, "onStartShouldSetResponder"))))) {
    return 1;
  }
  return zxv_truth(responder_call(kind, props,
                                  start ? (inwards ? "onStartShouldSetResponderCapture"
                                                   : "onStartShouldSetResponder")
                                        : (inwards ? "onMoveShouldSetResponderCapture"
                                                   : "onMoveShouldSetResponder")));
}

static void responder_hears(int start, int move, int cancel) {
  responder_call(responder.kind, responder_props,
                 start  ? "onResponderStart"
                 : move ? "onResponderMove"
                        : "onResponderEnd");
  if (cancel) {
    responder_ends();
  } else if (!start && !move &&
             !u_length(u_get(u_get(responder_packet, "nativeEvent"), "touches"))) {
    responder_call(responder.kind, responder_props, "onResponderRelease");
  } else {
    return;
  }
  responder_props = zxv_undefined();
  responder_blocks = 0;
}

/* The host tells every view around the contact, on the way in and on the way out. */
static zx_value responds(int kind, zx_value props, zx_value args) {
  zx_value source = u_at(args, 0), phase = u_get(source, "phase");
  int start = u_is(phase, "start"), move = u_is(phase, "move"),
      cancel = u_is(phase, "cancel"), rank = (int)u_num(source, "rank"),
      inwards = zxv_truth(u_get(source, "capture"));
  if (u_is(phase, "over")) {
    press_lost = responder_walks = 0;
    return zxv_boolean(0);
  }
  if (inwards && !rank) {
    responder_packet = responder_event(source, !start && !move);
    responder_walks = 1;
    record_touches(responder_packet, start, move);
    responder_updates = zxv_call0(react_updates);
    responder_asked = 0;
    if (start &&
        u_length(u_get(u_get(responder_packet, "nativeEvent"), "touches")) == 1) {
      responder_props = zxv_undefined();
      responder_blocks = press_lost = 0;
    }
  }
  if (start) {
    press_box = u_get(source, "box");
  }
  int taken = u_is_object(responder_props);
  asked_view = u_get(source, "listener");
  if (taken && responder.rank == rank) {
    responder_props = props;
    responder_view = asked_view;
  }
  if ((start || move) && !responder_asked && (!taken || rank < responder.rank) &&
      responder_wants(kind, props, start, inwards)) {
    responder_asked = 1;
    responder_takes(kind, rank, props);
  }
  if (inwards || rank) {
    return zxv_boolean(0);
  }
  if (start) {
    /* A text can refuse the contact, and then nobody presses. */
    press_lost = !u_is_object(responder_props) || !responder_presses(responder.kind);
  }
  if (u_is_object(responder_props)) {
    responder_hears(start, move, cancel);
  }
  return zxv_boolean(!zxv_equal(responder_updates, zxv_call0(react_updates)));
}

static zx_value view_responds(zx_value props, zx_value args) {
  return responds(RESPONDS_VIEW, props, args);
}

static zx_value press_responds(zx_value props, zx_value args) {
  return responds(RESPONDS_PRESS, props, args);
}

static zx_value switch_responds(zx_value props, zx_value args) {
  return responds(RESPONDS_SWITCH, props, args);
}

static zx_value scroll_responds(zx_value props, zx_value args) {
  return responds(RESPONDS_SCROLL, props, args);
}

static zx_value text_responds(zx_value props, zx_value args) {
  return responds(RESPONDS_TEXT, props, args);
}

/* A list may take the finger from a responder unless its onResponderGrant returned
 * true, as PanResponder's does. */
static zx_value gives_way(zx_value ignored, zx_value args) {
  (void)ignored;
  (void)args;
  return zxv_boolean(!responder_blocks);
}
