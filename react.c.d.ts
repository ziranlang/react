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
