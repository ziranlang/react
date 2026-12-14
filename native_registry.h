/* The host evaluates a registered root each time its surface is refreshed.
 * Each tag owns an independent React tree, including its effect lifetime. */
static zx_value applications, mounted_apps, make_root, wrap_component, root_context;

static zx_value registered_keys(void) {
  return zxv_keys(applications);
}

static zx_value registered_app(zx_value key) {
  return zxv_get(applications, key);
}

static zx_value render_app(zx_value state, zx_value args) {
  (void)args;
  zx_value component = u_get(state, "component");
  return u_is_function(component) ? zxv_call1(component, u_get(state, "props"))
                                  : zxv_null();
}

static zx_value unmount_app(zx_value tag) {
  zx_value key = zxv_to_string(tag), state = zxv_get(mounted_apps, key);
  if (u_is_object(state)) {
    zxv_set(mounted_apps, key, zxv_undefined());
    u_set(state, "component", zxv_undefined());
    zxv_call0(u_get(state, "root"));
  }
  return zxv_undefined();
}

static zx_value app_view(zx_value tag) {
  zx_value state = zxv_get(mounted_apps, zxv_to_string(tag));
  return u_is_object(state) ? zxv_call0(u_get(state, "root")) : zxv_null();
}

static zx_value mount_app(zx_value provider, zx_value args) {
  zx_value parameters = u_at(args, 0), tag = u_get(parameters, "rootTag");
  zx_value props = u_get(parameters, "initialProps");
  if (!zxv_is_number(tag)) {
    zxv_throw(zxv_error(zxv_string("AppRegistry requires a numeric rootTag")));
  }
  zx_value component = zxv_call0(provider);
  if (!u_is_function(component)) {
    zxv_throw(zxv_error(zxv_string("AppRegistry provider must return a component")));
  }
  unmount_app(tag);
  zx_value state = zxv_record("component", zxv_call1(wrap_component, component),
                              "props", u_is_object(props) ? props : zxv_object());
  u_set(state, "root",
        zxv_call3(make_root, zxv_bind(render_app, state), root_context, tag));
  zxv_set(mounted_apps, zxv_to_string(tag), state);
  return zxv_undefined();
}

static zx_value register_component(zx_value key, zx_value provider, zx_value section) {
  zxv_set(applications, key,
          zxv_record("component", provider, "run", zxv_bind(mount_app, provider),
                     "section", zxv_boolean(zxv_truth(section))));
  return key;
}

static zx_value register_section(zx_value key, zx_value provider) {
  return register_component(key, provider, zxv_boolean(1));
}

static zx_value register_runnable(zx_value key, zx_value run) {
  zxv_set(applications, key, zxv_record("run", run));
  return key;
}

static zx_value register_config(zx_value items) {
  for (size_t i = 0; i < u_length(items); i++) {
    zx_value item = u_at(items, i), key = u_get(item, "appKey"),
             run = u_get(item, "run");
    if (u_is_function(run)) {
      register_runnable(key, run);
    } else if (u_is_function(u_get(item, "component"))) {
      register_component(key, u_get(item, "component"), u_get(item, "section"));
    } else {
      zxv_throw(
          zxv_error(zxv_string("AppRegistry config requires a component or runnable")));
    }
  }
  return zxv_undefined();
}

static zx_value app_sections(void) {
  zx_value keys = registered_keys(), sections = zxv_object();
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i), app = registered_app(key);
    if (zxv_truth(u_get(app, "section"))) {
      zxv_set(sections, key, app);
    }
  }
  return sections;
}

static zx_value section_keys(void) {
  return zxv_keys(app_sections());
}

static zx_value run_application(zx_value key, zx_value parameters) {
  zx_value app = registered_app(key);
  if (!u_is_object(app)) {
    zxv_throw(zxv_error(zxv_concat(zxv_string("Unregistered application: "), key)));
  }
  return zxv_call1(u_get(app, "run"), parameters);
}

static zx_value app_registry(void) {
  applications = zxv_object();
  mounted_apps = zxv_object();
  zx_value api = zxv_object();
  u_set(api, "registerComponent", zxv_callback(register_component));
  u_set(api, "registerSection", zxv_callback(register_section));
  u_set(api, "registerRunnable", zxv_callback(register_runnable));
  u_set(api, "registerConfig", zxv_callback(register_config));
  u_set(api, "getAppKeys", zxv_callback(registered_keys));
  u_set(api, "getRunnable", zxv_callback(registered_app));
  u_set(api, "getSections", zxv_callback(app_sections));
  u_set(api, "getSectionKeys", zxv_callback(section_keys));
  u_set(api, "runApplication", zxv_callback(run_application));
  u_set(api, "unmountApplicationComponentAtRootTag", zxv_callback(unmount_app));
  return api;
}
