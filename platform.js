// Browser host interface. The renderer supplies the window's own viewport.
export function prepare() {
  return {
    call: () =>
      JSON.stringify({
        os: "web",
        version: navigator.userAgent,
        width: screen.width,
        height: screen.height,
        scale: devicePixelRatio,
        fontScale: 1
      })
  };
}
