#include "../ui/components.h"

/* Build and validate the entire mutation before handing one batch to the
 * Android preferences editor. JSON merging belongs to the ZX module. */
static zx_value storage_call;

static zx_value storage_merge(zx_value prior, zx_value patch) {
  if (!u_is_object(prior) || !u_is_object(patch)) {
    return patch;
  }
  zx_value keys = zxv_keys(patch);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i);
    zxv_set(prior, key, storage_merge(zxv_get(prior, key), zxv_get(patch, key)));
  }
  return prior;
}

static zx_value storage_json(zx_value text) {
  zx_value parsed = zxv_json_parse_safe(text);
  if (!zxv_truth(u_get(parsed, "ok")) || !u_is_object(u_get(parsed, "value"))) {
    zxv_throw(zxv_type_error(zxv_string("Expected a JSON object")));
  }
  return u_get(parsed, "value");
}

static zx_value storage_read(zx_value keys) {
  return zxv_call2(storage_call, zxv_string("storageRead"), keys);
}

/* The object forms of the batches: names in, a record of values out. */
static zx_value storage_record(zx_value pairs) {
  zx_value out = zxv_object();
  for (size_t i = 0; i < u_length(pairs); i++) {
    zx_value value = u_at(u_at(pairs, i), 1);
    zxv_set(out, u_at(u_at(pairs, i), 0), u_is_undefined(value) ? zxv_null() : value);
  }
  return out;
}

static zx_value storage_pairs(zx_value record) {
  zx_value out = zxv_array(), keys = zxv_keys(record);
  for (size_t i = 0; i < u_length(keys); i++) {
    u_push(out, zxv_list(u_at(keys, i), zxv_get(record, u_at(keys, i))));
  }
  return out;
}

static zx_value storage_run(zx_value state, zx_value ignored) {
  (void)ignored;
  zx_value op = u_get(state, "op"), args = u_get(state, "args"), key = u_at(args, 0);
  if (u_is(op, "getMany") || u_is(op, "setMany") || u_is(op, "removeMany")) {
    int get = u_is(op, "getMany"), set = u_is(op, "setMany");
    if (set && !u_is_object(key)) {
      zxv_throw(zxv_type_error(zxv_string("Expected a record of storage entries")));
    }
    zx_value batch = zxv_record("op",
                                zxv_string(get   ? "multiGet"
                                           : set ? "multiSet"
                                                 : "multiRemove"),
                                "args", zxv_list(set ? storage_pairs(key) : key)),
             result = storage_run(batch, zxv_undefined());
    return get ? storage_record(result) : result;
  }
  if (u_is(op, "getAllKeys")) {
    return zxv_call2(storage_call, zxv_string("storageKeys"), zxv_array());
  }
  if (u_is(op, "clear")) {
    zxv_call2(storage_call, zxv_string("storageClear"), zxv_array());
    return zxv_undefined();
  }
  int read = u_is(op, "getItem") || u_is(op, "multiGet"),
      remove = u_is(op, "removeItem") || u_is(op, "multiRemove"),
      merge = u_is(op, "mergeItem") || u_is(op, "multiMerge");
  int batch = zxv_char_code(op, 0) == 'm' && !u_is(op, "mergeItem");
  zx_value items = batch
                       ? key
                       : zxv_list(read || remove ? key : zxv_list(key, u_at(args, 1))),
           keys = zxv_array(), updates = zxv_array();
  if (!zxv_is_array(items)) {
    zxv_throw(zxv_type_error(zxv_string("Expected a storage batch")));
  }
  for (size_t i = 0; i < u_length(items); i++) {
    zx_value item = u_at(items, i), name = read || remove ? item : u_at(item, 0);
    if (!zxv_is_string(name) ||
        (!read && !remove && (!zxv_is_array(item) || !zxv_is_string(u_at(item, 1))))) {
      zxv_throw(zxv_type_error(zxv_string("Expected string keys and values")));
    }
    u_push(keys, name);
  }
  if (read) {
    zx_value result = storage_read(keys);
    return batch ? result : u_at(u_at(result, 0), 1);
  }
  zx_value previous = merge ? storage_read(keys) : zxv_array();
  for (size_t i = 0; i < u_length(items); i++) {
    zx_value value = remove ? zxv_null() : u_at(u_at(items, i), 1);
    if (merge) {
      zx_value last = u_at(u_at(previous, i), 1);
      for (size_t j = i; j > 0; j--) {
        if (zxv_equal(u_at(keys, i), u_at(keys, j - 1))) {
          last = u_at(u_at(updates, j - 1), 1);
          break;
        }
      }
      zx_value patch = storage_json(value);
      value = zxv_json_stringify(
          u_is_null(last) ? patch : storage_merge(storage_json(last), patch));
    }
    u_push(updates, zxv_list(u_at(keys, i), value));
  }
  zxv_call2(storage_call, zxv_string("storageWrite"), updates);
  return zxv_undefined();
}

static zx_value storage_operation(zx_value op, zx_value args) {
  zx_value promise = zxv_promise_with_resolvers(),
           outcome =
               zxv_protect(zxv_bind(storage_run, zxv_record("op", op, "args", args))),
           result = u_at(outcome, 1);
  int ok = zxv_truth(u_at(outcome, 0));
  zxv_call1(u_get(promise, ok ? "resolve" : "reject"), result);
  if (u_length(args)) {
    zx_value callback = u_at(args, u_length(args) - 1);
    if (u_is_function(callback)) {
      zxv_call2(callback, ok ? zxv_null() : result, ok ? result : zxv_undefined());
    }
  }
  return u_get(promise, "promise");
}

typedef union StorageText {
  const char *text;
  ZX_NULL zx_value missing;
} StorageText;

typedef struct StorageItems {
  ZX_STRING_INDEX StorageText item;
} StorageItems;

typedef struct StorageEntries {
  ZX_STRING_INDEX const char *entry;
} StorageEntries;

/* The current methods, then the older ones that take pairs and a callback. */
// clang-format off
ZX_TYPE_NAME("AsyncStorage") typedef struct AsyncStorage {
  ZX_PROMISE StorageText (*getItem)(const char *key);
  ZX_PROMISE void (*setItem)(const char *key, const char *value);
  ZX_PROMISE void (*removeItem)(const char *key);
  ZX_PROMISE StorageItems (*getMany)(
      ZX_ARRAY const char *keys);
  ZX_PROMISE void (*setMany)(StorageEntries entries);
  ZX_PROMISE void (*removeMany)(
      ZX_ARRAY const char *keys);
  ZX_PROMISE ZX_ARRAY const char *(*getAllKeys)(void);
  ZX_PROMISE void (*clear)(void);
  zx_value mergeItem;
  zx_value multiGet;
  zx_value multiSet;
  zx_value multiRemove;
  zx_value multiMerge;
} AsyncStorage;

ZX_NAME("default") extern const AsyncStorage storage_api;
// clang-format on

static void zx_module_init(void) {
  zxv_declared_public();
  storage_call = zxv_import("./native.c", "react_android_sync");
  zx_value api = zxv_object();
  const char *ops[] = {"getItem",  "setItem",  "mergeItem",   "removeItem",
                       "multiGet", "multiSet", "multiRemove", "multiMerge",
                       "getMany",  "setMany",  "removeMany",  "getAllKeys",
                       "clear"};
  for (size_t i = 0; i < u_count(ops); i++) {
    u_set(api, ops[i], zxv_bind(storage_operation, zxv_string(ops[i])));
  }
  zxv_export("default", api);
}
