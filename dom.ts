import type { Element } from "ziran";
import { useActionState } from "./index";
import type { ReactNode } from "./index";
import { react_portal, react_flush_sync } from "./react.c";

export const createPortal = react_portal as (
  children: ReactNode,
  container: object,
  key?: string | number | null
) => Element;

export const flushSync = react_flush_sync as <T>(callback: () => T) => T;

// React DOM retains the original form hook name for existing applications.
export const useFormState = useActionState;

export default {
  useFormState,
  flushSync,
  createPortal
};
