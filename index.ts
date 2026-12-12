import type { Element } from "ziran";
import {
  react_root,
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
  react_fragment
} from "./react.c";

type Dispatch = (action: any) => void;
type State = [any, Dispatch];
type Component = (props: any) => Element;

export const createRoot = react_root as (render: () => Element) => () => Element;
export const component = react_component as (render: Component) => Component;
export const useState = react_state as (initial: any) => State;
export const useReducer = react_reducer as (
  reducer: (state: any, action: any) => any,
  initial: any,
  init?: (value: any) => any
) => State;
export const useMemo = react_memo as (compute: () => any, deps: unknown[]) => any;
export const useCallback = react_callback as (callback: any, deps: unknown[]) => any;
export const useRef = react_ref as (initial: any) => { current: any };
export const useId = react_id as () => string;
export const createRef = react_create_ref as () => { current: any };
export const createElement = react_element as (
  tag: string,
  props: any,
  children?: unknown
) => Element;
export const cloneElement = react_clone as (
  element: Element,
  props: any,
  children?: unknown
) => Element;
export const isValidElement = react_valid as (node: unknown) => boolean;
export const Fragment = react_fragment as (props: { children?: unknown }) => Element;
