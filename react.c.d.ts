export function react_flush_sync(callback: unknown): unknown;

export function react_dom_root(container: unknown): unknown;

export function react_portal(
  children: unknown,
  container: unknown,
  key?: unknown
): unknown;

export function react_root(render: unknown): unknown;

export function react_component(render: unknown): unknown;

export function react_state(initial: unknown): unknown;

export function react_reducer(
  reducer: unknown,
  initial: unknown,
  init?: unknown
): unknown;

export function react_memo(compute: unknown, deps: unknown): unknown;

export function react_callback(callback: unknown, deps: unknown): unknown;

export function react_ref(initial: unknown): unknown;

export function react_id(): unknown;

export function react_create_ref(): unknown;

export function react_element(
  tag: unknown,
  props: unknown,
  children?: unknown
): unknown;

export function react_clone(
  element: unknown,
  props: unknown,
  children?: unknown
): unknown;

export function react_valid(node: unknown): boolean;

export function react_fragment(props: unknown): unknown;

export function react_pure(render: unknown, compare?: unknown): unknown;

export function react_effect(setup: unknown, deps?: unknown): void;

export function react_layout(setup: unknown, deps?: unknown): void;

export function react_insert(setup: unknown, deps?: unknown): void;

export function react_effect_event(handler: unknown): unknown;

export function react_imperative(ref: unknown, create: unknown, deps?: unknown): void;

export function react_store(subscribe: unknown, snapshot: unknown): unknown;

export function react_debug(value: unknown, format?: unknown): void;

export function react_cache(fn: unknown): unknown;

export function react_cache_signal(): unknown;

export function react_children(): unknown;

export function react_context(initial: unknown): unknown;

export function react_read_context(context: unknown): unknown;

export function react_forward(render: unknown): unknown;

export function react_activity(): unknown;

export function react_view_transition(): unknown;

export function react_action_state(action: unknown, initial: unknown): unknown;

export function react_deferred(value: unknown, initial?: unknown): unknown;

export function react_start_transition(action: unknown): void;

export function react_add_transition_type(name: unknown): void;

export function react_base_class(pure: boolean): unknown;

export function react_optimistic(initial: unknown, reducer?: unknown): unknown;

export function react_transition(): unknown;

export function react_suspense(): unknown;

export function react_lazy(loader: unknown): unknown;

export function react_use(resource: unknown): unknown;
