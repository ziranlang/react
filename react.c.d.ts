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
