import { createElement } from "../../index.c";
import { AppRegistry, FlatList, renderApplication } from "../../native.c";

function scrollport(node: any): any {
  if (node?.props?.onScrollLayout) {
    return node;
  }
  if (Array.isArray(node)) {
    for (const child of node) {
      const found = scrollport(child);
      if (found) {
        return found;
      }
    }
  } else if (node?.children) {
    return scrollport(node.children);
  }
  return null;
}

// Drive a mounted FlatList without a display. Keep the same scroll target across
// renders so the list sees the current offset and viewport on every event.
export function mountList(
  name: string,
  rootTag: number,
  props: object,
  viewport: { width: number; height: number; contentHeight: number }
) {
  AppRegistry.registerComponent(name, () => () => createElement(FlatList, props));
  AppRegistry.runApplication(name, { rootTag });
  const render = () => scrollport((renderApplication(rootTag) as any).children[0]());
  const target = {
    scrollTop: 0,
    scrollLeft: 0,
    clientHeight: viewport.height,
    clientWidth: viewport.width,
    scrollHeight: viewport.contentHeight,
    scrollWidth: viewport.width
  };
  const event = { currentTarget: target };
  let node = render();
  node.props.onScrollLayout(event);
  node = render();
  return {
    target,
    scrollTo(offset: number) {
      target.scrollTop = offset;
      node.props.onScroll(event);
      node = render();
      return node.children;
    },
    unmount: () => AppRegistry.unmountApplicationComponentAtRootTag(rootTag)
  };
}
