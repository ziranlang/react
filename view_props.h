/* Adapt intrinsic React props for ZX views: style objects become CSS text and
 * form callbacks receive React events. */
static zx_value ignore_event(zx_value event, zx_value args) {
  (void)args;
  (void)event;
  return zxv_undefined();
}

static zx_value prevent_event(zx_value event, zx_value args) {
  (void)args;
  u_set(event, "defaultPrevented", zxv_boolean(1));
  return zxv_undefined();
}

/* The ZX host delivers a text value or nothing. React handlers receive an event
 * whose target describes the element and its current value. */
static zx_value form_event(zx_value binding, zx_value args) {
  zx_value props = u_get(binding, "props"), target = zxv_object();
  zx_value event = zxv_object(), type = u_get(binding, "type");
  u_set(target, "id", u_read(props, "id"));
  u_set(target, "name", u_read(props, "name"));
  if (u_is(type, "change")) {
    u_set(target, "value", u_at(args, 0));
  }
  u_set(event, "type", type);
  u_set(event, "target", target);
  u_set(event, "currentTarget", target);
  u_set(event, "defaultPrevented", zxv_boolean(u_is(type, "submit")));
  u_set(event, "preventDefault", zxv_bind(prevent_event, event));
  u_set(event, "stopPropagation", zxv_bind(ignore_event, event));
  if (u_is(type, "submit")) {
    u_set(event, "submitted", u_get(u_at(args, 0), "submitted"));
  }
  return zxv_call1(u_get(binding, "handler"), event);
}

static zx_value both_handlers(zx_value handlers, zx_value args) {
  zxv_call(u_at(handlers, 0), args);
  return zxv_call(u_at(handlers, 1), args);
}

static zx_value style_value(zx_value style) {
  style = u_eval(style);
  return u_is_object(style) ? style_text(style) : style;
}

static zx_value style_binding(zx_value style, zx_value args) {
  (void)args;
  return style_value(style);
}

static int text_control(zx_value tag, zx_value props) {
  if (u_is(tag, "textarea")) {
    return 1;
  }
  zx_value type = u_read(props, "type");
  return u_is(tag, "input") && !u_is(type, "checkbox") && !u_is(type, "radio") &&
         !u_is(type, "range");
}

static zx_value form_handler(zx_value handler, zx_value props, const char *type) {
  zx_value binding = zxv_object();
  u_set(binding, "handler", handler);
  u_set(binding, "props", props);
  u_set(binding, "type", zxv_string(type));
  return zxv_bind(form_event, binding);
}

/* React's text onChange follows every edit, so it listens to ZX input. */
static zx_value view_props(zx_value tag, zx_value props) {
  zx_value submit = u_get(props, "onSubmit"), change = u_get(props, "onChange");
  zx_value style = u_get(props, "style");
  int text = u_is_function(change) && text_control(tag, props);
  int styled = u_is_object(style) || u_is_function(style);
  if (!(u_is(tag, "form") && u_is_function(submit)) && !text && !styled) {
    return props;
  }
  zx_value result = zxv_object(), keys = zxv_keys(props);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i);
    if (!text || !u_is(key, "onChange")) {
      zxv_set(result, key, zxv_get(props, key));
    }
  }
  if (styled) {
    u_set(result, "style",
          u_is_function(style) ? zxv_bind(style_binding, style) : style_text(style));
  }
  if (u_is(tag, "form") && u_is_function(submit)) {
    u_set(result, "onSubmit", form_handler(submit, props, "submit"));
  }
  if (text) {
    zx_value listener = form_handler(change, props, "change");
    if (u_is_function(u_get(props, "onInput"))) {
      zx_value handlers = zxv_array();
      u_push(handlers, u_get(props, "onInput"));
      u_push(handlers, listener);
      listener = zxv_bind(both_handlers, handlers);
    }
    u_set(result, "onInput", listener);
  }
  return result;
}
