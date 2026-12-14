import type { Element } from "ziran";
import type { ReactNode } from "./index";
import { react_portal } from "./react.c";

export const createPortal = react_portal as (
  children: ReactNode,
  container: object,
  key?: string | number | null
) => Element;

export default {
  createPortal
};
