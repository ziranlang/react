import type { ReactNode } from "./index";
import { react_dom_root } from "./react.c";

// Preserve JSX component values until the renderer visits the selected tree.
export type JSXRuntime = "preserve";
export type JSXEvent = {
  target: any;
  currentTarget: any;
  nativeEvent: any;
  type: string;
  defaultPrevented: boolean;
  preventDefault: () => void;
  stopPropagation: () => void;
  key: string;
  code: string;
  altKey: boolean;
  ctrlKey: boolean;
  metaKey: boolean;
  shiftKey: boolean;
  pointerType: string;
  button: number;
  clientX: number;
  clientY: number;
  dataTransfer: any;
};

export type Root = { render: (children: ReactNode) => void; unmount: () => void };
export const createRoot = react_dom_root as (container: object) => Root;

export default {
  createRoot
};
