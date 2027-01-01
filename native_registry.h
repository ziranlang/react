/* The host evaluates a registered root each time its surface is refreshed.
 * Each tag owns an independent React tree, including its effect lifetime. */
static zx_value applications, mounted_apps, make_root, wrap_component, root_context;

static zx_value section_apps, task_providers, running_tasks;

static zx_value registered_keys(void) {
  return zxv_keys(applications);
}

static zx_value registered_app(zx_value key) {
  return zxv_get(applications, key);
}

/* What a program may put around every application: a component, and a style for the
 * root view. A hook may make the component of each application in its own way. */
static zx_value app_wrapper, app_style, app_hook;

static zx_value set_app_wrapper(zx_value provider) {
  app_wrapper = provider;
  return zxv_undefined();
}

static zx_value set_app_style(zx_value provider) {
  app_style = provider;
  return zxv_undefined();
}

static zx_value set_app_hook(zx_value hook) {
  app_hook = hook;
  return zxv_undefined();
}

static zx_value render_app(zx_value state, zx_value args) {
  (void)args;
  zx_value component = u_get(state, "component"), wrapper = u_get(state, "wrapper");
  if (!u_is_function(component)) {
    return zxv_null();
  }
  zx_value node = zxv_call1(component, u_get(state, "props"));
  if (!u_is_function(wrapper)) {
    return node;
  }
  return zxv_call1(
      wrapper, zxv_record("initialProps", u_get(state, "initial"), "children", node));
}

static zx_value unmount_app(zx_value tag) {
  zx_value key = zxv_to_string(tag), state = zxv_get(mounted_apps, key);
  if (u_is_object(state)) {
    zxv_delete_property(mounted_apps, key);
    u_set(state, "component", zxv_undefined());
    zxv_call0(u_get(u_get(state, "root"), "unmount"));
  }
  return zxv_undefined();
}

static zx_value notice_tag;
static void add_notices(zx_value children, zx_value tag);

static void read_direction(void);

static zx_value app_view(zx_value tag) {
  zx_value state = zxv_get(mounted_apps, zxv_to_string(tag));
  if (!u_is_object(state)) {
    return zxv_null();
  }
  /* React Native mounts an app inside a root view that fills its surface. */
  /* The host establishes the surface bounds before visiting its children.
   * Calling the root here would initialize hooks against the default viewport,
   * before the enclosing window has been visited. Keep the render deferred. */
  zx_value view = u_get(u_get(state, "root"), "refresh");
  /* A key reaches the document handler even when nothing has the focus. Only scroll
   * views close the keyboard at a tap. */
  zx_value taps = zxv_record("persistTaps", zxv_string("always")),
           children = zxv_list(view), own = u_get(state, "style"),
           style = zxv_string("display:flex;flex-direction:column;"
                              "width:100%;height:100%;"
                              "min-width:0;min-height:0");
  add_notices(children, tag);
  if (runs_rtl) {
    style = u_suffix(style, ";direction:rtl");
  }
  if (u_is_object(own)) {
    zx_value more = zxv_object();
    merge(more, own);
    native_style(more);
    style = zxv_concat(u_suffix(style, ";"), style_text(more));
  }
  return u_element(zxv_string("div"),
                   zxv_record("onDocumentKeyDown", back_callback, "scrollRules", taps,
                              "style", style),
                   children);
}

static zx_value mount_app(zx_value app, zx_value args) {
  zx_value parameters = u_at(args, 0), tag = u_get(parameters, "rootTag");
  zx_value props = u_get(parameters, "initialProps");
  if (!zxv_is_number(tag)) {
    zxv_throw(zxv_error(zxv_string("AppRegistry requires a numeric rootTag")));
  }
  zx_value provider = u_get(app, "provider");
  zx_value component = u_is_function(app_hook)
                           ? zxv_call2(app_hook, provider, zxv_object())
                           : zxv_call0(provider);
  if (!u_is_function(component)) {
    zxv_throw(zxv_error(zxv_string("AppRegistry provider must return a component")));
  }
  zx_value state = zxv_get(mounted_apps, zxv_to_string(tag));
  zx_value initial = u_is_object(props) ? props : zxv_object();
  props = zxv_object();
  merge(props, initial);
  u_set(props, "rootTag", tag);
  /* A surface update reuses the root, including hooks and effect cleanups. */
  if (u_is_object(state) && zxv_equal(u_get(state, "type"), component)) {
    u_set(state, "props", props);
    u_set(state, "initial", initial);
    zxv_call0(u_get(u_get(state, "root"), "invalidate"));
    return zxv_undefined();
  }
  unmount_app(tag);
  read_direction();
  state =
      zxv_record("type", component, "component", zxv_call1(wrap_component, component),
                 "props", props, "initial", initial);
  if (u_is_function(app_wrapper)) {
    zx_value wrapper = zxv_call2(app_wrapper, parameters, u_get(app, "key"));
    u_set(state, "wrapper",
          u_is_function(wrapper) ? zxv_call1(wrap_component, wrapper) : wrapper);
  }
  if (u_is_function(app_style)) {
    u_set(state, "style", zxv_call1(app_style, parameters));
  }
  u_set(state, "root",
        zxv_call3(make_root, zxv_bind(render_app, state), root_context, tag));
  zxv_set(mounted_apps, zxv_to_string(tag), state);
  notice_tag = tag;
  return zxv_undefined();
}

static zx_value register_component(zx_value key, zx_value provider, zx_value section) {
  zx_value run = zxv_bind(mount_app, zxv_record("key", key, "provider", provider));
  zxv_set(applications, key, run);
  if (zxv_truth(section)) {
    zxv_set(section_apps, key, run);
  }
  return key;
}

/* Public optional arguments use the bound argument array, preserving omission. */
static zx_value register_component_args(zx_value ignored, zx_value args) {
  (void)ignored;
  return register_component(u_at(args, 0), u_at(args, 1), u_at(args, 2));
}

static zx_value register_section(zx_value key, zx_value provider) {
  return register_component(key, provider, zxv_boolean(1));
}

static zx_value register_runnable(zx_value key, zx_value run) {
  zxv_set(applications, key, run);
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
  zx_value sections = zxv_object();
  merge(sections, section_apps);
  return sections;
}

static zx_value section_keys(void) {
  return zxv_keys(section_apps);
}

static zx_value registry_snapshot(void) {
  zx_value runnables = zxv_object();
  merge(runnables, applications);
  return zxv_record("sections", section_keys(), "runnables", runnables);
}

static zx_value run_application(zx_value key, zx_value parameters, zx_value mode) {
  zx_value app = registered_app(key);
  if (!u_is_function(app)) {
    zxv_throw(zxv_error(zxv_concat(zxv_string("Unregistered application: "), key)));
    return zxv_undefined();
  }
  if (!zxv_equal(mode, zxv_number(2)) && !zxv_equal(mode, zxv_number(3))) {
    mode = zxv_number(1);
  }
  return zxv_call2(app, parameters, mode);
}

static zx_value register_task(zx_value key, zx_value provider, zx_value cancel) {
  zxv_set(task_providers, key, zxv_record("provider", provider, "cancel", cancel));
  return zxv_undefined();
}

static zx_value register_simple_task(zx_value key, zx_value provider) {
  return register_task(key, provider, zxv_undefined());
}

static zx_value finish_task(zx_value id, zx_value args) {
  (void)args;
  zx_value support = lookup(zxv_string("HeadlessJsTaskSupport"));
  if (u_is_object(support)) {
    zxv_method1(support, "notifyTaskFinished", id);
  }
  return zxv_undefined();
}

static zx_value task_failed(zx_value id, zx_value reason) {
  finish_task(id, zxv_undefined());
  log_show(zxv_string("error"), reason);
  zxv_throw(reason);
  return zxv_undefined();
}

static zx_value start_task(zx_value id, zx_value key, zx_value data) {
  zx_value entry = zxv_get(task_providers, key);
  if (!u_is_object(entry)) {
    log_show(zxv_string("warn"),
             zxv_concat(zxv_string("No task registered for key "), key));
    return finish_task(id, zxv_undefined());
  }
  zxv_set(running_tasks, zxv_to_string(id), key);
  zx_value task = zxv_call0(u_get(entry, "provider"));
  zx_value result = zxv_call1(task, data);
  wait_for(result, zxv_callback(finish_task), zxv_callback(task_failed), id);
  return zxv_undefined();
}

static zx_value cancel_task(zx_value id, zx_value key) {
  zx_value entry = zxv_get(task_providers, key);
  if (!u_is_object(entry)) {
    zxv_throw(zxv_error(
        zxv_concat(zxv_string("No task canceller registered for key "), key)));
    return zxv_undefined();
  }
  zx_value provider = u_get(entry, "cancel");
  if (u_is_function(provider)) {
    zxv_call0(zxv_call0(provider));
    finish_task(id, zxv_undefined());
  }
  return zxv_undefined();
}

static zx_value run_application_args(zx_value ignored, zx_value args) {
  (void)ignored;
  return run_application(u_at(args, 0), u_at(args, 1), u_at(args, 2));
}

static zx_value app_registry(void) {
  applications = zxv_object();
  section_apps = zxv_object();
  running_tasks = zxv_object();
  task_providers = zxv_object();
  mounted_apps = zxv_object();
  zx_value api = zxv_object();
  u_set(api, "registerComponent", zxv_bind(register_component_args, zxv_undefined()));
  u_set(api, "registerSection", zxv_callback(register_section));
  u_set(api, "registerRunnable", zxv_callback(register_runnable));
  u_set(api, "registerConfig", zxv_callback(register_config));
  u_set(api, "getAppKeys", zxv_callback(registered_keys));
  u_set(api, "getRunnable", zxv_callback(registered_app));
  u_set(api, "getSections", zxv_callback(app_sections));
  u_set(api, "getSectionKeys", zxv_callback(section_keys));
  u_set(api, "getRegistry", zxv_callback(registry_snapshot));
  u_set(api, "setSurfaceProps", zxv_bind(run_application_args, zxv_undefined()));
  u_set(api, "registerHeadlessTask", zxv_callback(register_simple_task));
  u_set(api, "registerCancellableHeadlessTask", zxv_callback(register_task));
  u_set(api, "startHeadlessTask", zxv_callback(start_task));
  u_set(api, "cancelHeadlessTask", zxv_callback(cancel_task));
  u_set(api, "runApplication", zxv_bind(run_application_args, zxv_undefined()));
  u_set(api, "unmountApplicationComponentAtRootTag", zxv_callback(unmount_app));
  u_set(api, "setWrapperComponentProvider", zxv_callback(set_app_wrapper));
  u_set(api, "setRootViewStyleProvider", zxv_callback(set_app_style));
  u_set(api, "setComponentProviderInstrumentationHook", zxv_callback(set_app_hook));
  return api;
}
