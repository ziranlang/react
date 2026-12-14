import type { Element } from "ziran";
import {
  react_root,
  react_optimistic,
  react_transition,
  react_suspense,
  react_lazy,
  react_use,
  react_base_class,
  react_activity,
  react_view_transition,
  react_action_state,
  react_deferred,
  react_start_transition,
  react_add_transition_type,
  react_context,
  react_read_context,
  react_forward,
  react_component,
  react_state,
  react_reducer,
  react_memo,
  react_callback,
  react_ref,
  react_id,
  react_create_ref,
  react_element,
  react_clone,
  react_valid,
  react_fragment,
  react_pure,
  react_children,
  react_effect,
  react_layout,
  react_insert,
  react_effect_event,
  react_imperative,
  react_store,
  react_debug,
  react_cache,
  react_cache_signal
} from "./react.c";

export type JSXNamespace = "React";
export type ReactNode =
  Element | string | number | boolean | null | undefined | readonly ReactNode[];
export type CSSProperties = { [name: string]: string | number | undefined };
export type FormEvent<T = any> = {
  currentTarget: T;
  target: any;
  nativeEvent: any;
  type: string;
  preventDefault: () => void;
  stopPropagation: () => void;
  defaultPrevented: boolean;
};
export type JSXFormEvent = FormEvent;
export type KeyboardEvent<T = any> = FormEvent<T> & {
  key: string;
  code: string;
  altKey: boolean;
  ctrlKey: boolean;
  metaKey: boolean;
  shiftKey: boolean;
};

type Dispatch = (action: any) => void;
type State = [any, Dispatch];
type Component = (props: any) => Element;

export const createRoot = react_root as (render: () => Element) => () => Element;
export const component = react_component as (render: Component) => Component;
type StateResult<T> = [T, (action: T | ((previous: T) => T)) => void];
export const useState = react_state as {
  <T = any>(initial: T | (() => T)): StateResult<T>;
  <T = undefined>(): StateResult<T | undefined>;
};
export const useReducer = react_reducer as (
  reducer: (state: any, action: any) => any,
  initial: any,
  init?: (value: any) => any
) => State;
export const useMemo = react_memo as <T = any>(
  compute: () => T,
  deps: readonly unknown[]
) => T;
export const useCallback = react_callback as <T = any>(
  callback: T,
  deps: readonly unknown[]
) => T;
export const useRef = react_ref as <T = any>(initial: T | null) => { current: T };
export const useId = react_id as () => string;
export const createRef = react_create_ref as () => { current: any };
export const createElement = react_element as (
  tag: string | Component,
  props: any,
  children?: unknown
) => Element;
export const cloneElement = react_clone as (
  element: Element,
  props: any,
  children?: unknown
) => Element;
export const isValidElement = react_valid as (node: unknown) => boolean;
export const Fragment = react_fragment as (props: {
  key?: string | number | null;
  children: (() => Element)[];
}) => Element;

type Effect = (setup: () => void | (() => void), deps?: readonly unknown[]) => void;
export const memo = react_pure as (
  render: Component,
  compare?: (previous: any, next: any) => boolean
) => Component;
export const useEffect = react_effect as Effect;
export const useLayoutEffect = react_layout as Effect;
export const useInsertionEffect = react_insert as Effect;
export const useEffectEvent = react_effect_event as (handler: any) => any;
export const useImperativeHandle = react_imperative as (
  ref: any,
  create: () => any,
  deps?: readonly unknown[]
) => void;
export const useSyncExternalStore = react_store as (
  subscribe: (update: () => void) => () => void,
  snapshot: () => any
) => any;
export const useDebugValue = react_debug as (
  value: any,
  format?: (value: any) => unknown
) => void;
export const cache = react_cache as (fn: any) => any;
export const cacheSignal = react_cache_signal as () => null;
export const StrictMode = react_fragment as (props: { children?: unknown }) => Element;
export const Profiler = react_fragment as (props: {
  id: string;
  onRender: (...args: any[]) => void;
  children?: unknown;
}) => Element;

export const Children = react_children() as {
  count: (children: unknown) => number;
  only: (child: unknown) => Element;
  toArray: (children: unknown) => any[];
  forEach: (children: unknown, fn: (child: any, index: number) => void) => void;
  map: (
    children: unknown,
    fn: (child: any, index: number) => any
  ) => any[] | null | undefined;
};

interface Context {
  Provider: (props: { value: any; children: (() => Element)[] }) => Element;
  Consumer: (props: { children: (value: any) => Element }) => Element;
}

export const createContext = react_context as (initial: any) => Context;
export const useContext = react_read_context as (context: Context) => any;
export const use = react_use as (resource: Context | Promise<any>) => any;
export const forwardRef = react_forward as (
  render: (props: any, ref: any) => Element
) => Component;

export const Activity = react_activity() as (props: {
  mode?: "hidden" | "visible";
  children: (() => Element)[];
}) => Element;
export const ViewTransition = react_view_transition() as (props: {
  name?: string;
  onUpdate?: (view: any, types: string[]) => void;
  children: (() => Element)[];
}) => Element;
export const startTransition = react_start_transition as (action: () => void) => void;
export const addTransitionType = react_add_transition_type as (name: string) => void;
export const useDeferredValue = react_deferred as (value: any, initial?: any) => any;
export const useActionState = react_action_state as (
  action: (previous: any, payload: any) => any,
  initial: any
) => [any, Dispatch, boolean];

interface ClassAdapter {
  extend: (initialize: (instance: any) => void) => Component;
}

export const Component = react_base_class(false) as ClassAdapter;
export const PureComponent = react_base_class(true) as ClassAdapter;

export const Suspense = react_suspense() as (props: {
  fallback?: unknown;
  children: (() => Element)[];
}) => Element;
export const lazy = react_lazy as (
  loader: () => Promise<{ default: Component }>
) => Component;
export const useTransition = react_transition as () => [
  boolean,
  (action: () => void) => void
];
export const useOptimistic = react_optimistic as (
  initial: any,
  reducer?: (state: any, action: any) => any
) => State;

export default {
  useState,
  useReducer,
  useMemo,
  useCallback,
  useRef,
  useId,
  createRef,
  createElement,
  cloneElement,
  isValidElement,
  Fragment,
  memo,
  useEffect,
  useLayoutEffect,
  useInsertionEffect,
  useEffectEvent,
  useImperativeHandle,
  useSyncExternalStore,
  useDebugValue,
  cache,
  cacheSignal,
  StrictMode,
  Profiler,
  Children,
  createContext,
  useContext,
  use,
  forwardRef,
  Activity,
  ViewTransition,
  startTransition,
  addTransitionType,
  useDeferredValue,
  useActionState,
  Component,
  PureComponent,
  Suspense,
  lazy,
  useTransition,
  useOptimistic
};
