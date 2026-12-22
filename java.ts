import { createElement, createRoot, useState } from "./index.c";

/** The function behind a Java lambda or method reference. React calls it directly. */
function callback(value: any): any {
  if (typeof value !== "object" || value === null) {
    return value;
  }
  const values = Object.values(value);
  const only = values.length === 1 ? values[0] : undefined;
  return typeof only === "function" ? only : value;
}

/** Properties as name and value pairs, for languages without object literals. */
function props(...pairs: any[]): any {
  if (pairs.length % 2) {
    throw Error("React.props needs a value for every name");
  }
  const result: any = {};
  for (let i = 0; i < pairs.length; i += 2) {
    const name: string = pairs[i];
    result[name] = callback(pairs[i + 1]);
  }
  return result;
}

/** A state value with `get()` and `set(value)`, for languages without tuples. */
function state(initial: any): any {
  const [value, set] = useState(initial);
  return { get: () => value, set };
}

function element(type: any, properties: any, ...children: any[]): any {
  return createElement(callback(type), properties, ...children);
}

function root(component: any): any {
  return createRoot(callback(component));
}

export const React = {
  createElement: element,
  createRoot: root,
  props,
  useState: state
};
