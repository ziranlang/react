// Browser host interface. The renderer supplies the window's own viewport.
export function prepare() {
  // The last moment to save. A page that closes ends the program at pagehide, before
  // it is hidden. This listener is older than that one and so comes first.
  let windowState;
  const lifetime = new AbortController();
  const tell = (event) =>
    windowState?.(
      event.type === "pagehide" || document.hidden ? "background" : "active"
    );
  if (typeof document !== "undefined") {
    document.addEventListener("visibilitychange", tell, { signal: lifetime.signal });
    addEventListener("pagehide", tell, { signal: lifetime.signal });
  }
  return {
    dispose() {
      lifetime.abort();
    },
    callValue(request) {
      if (request === "document") {
        return document;
      }
      if (request?.windowState) {
        windowState = request.windowState;
        return document.hidden ? "background" : "active";
      }
      if (request?.resetForm) {
        // Named controls can shadow the form's reset method.
        const form = request.resetForm;
        return form.ownerDocument.defaultView.HTMLFormElement.prototype.reset.call(
          form
        );
      }
      if (request?.form) {
        const FormData = request.form.ownerDocument.defaultView.FormData;
        return new FormData(request.form, request.submitter ?? undefined);
      }
    },
    call(request) {
      if (request.startsWith("color:")) {
        const color = request.slice(6);
        if (!CSS.supports("color", color)) {
          return;
        }
        const context = document.createElement("canvas").getContext("2d");
        context.fillStyle = color;
        context.fillRect(0, 0, 1, 1);
        const [r, g, b, a] = context.getImageData(0, 0, 1, 1).data;
        return String(((r * 256 + g) * 256 + b) * 256 + a);
      }
      if (request !== "metrics") {
        if (!request.startsWith("{")) {
          return;
        }
        const { op } = JSON.parse(request);
        if (op === "networkState") {
          const online = navigator.onLine;
          return JSON.stringify({
            value: {
              type: online ? "unknown" : "none",
              isConnected: online,
              isInternetReachable: online ? null : false,
              details: null
            }
          });
        }
        if (op === "isRTL") {
          return JSON.stringify({ value: document.dir === "rtl" });
        }
        if (op === "doLeftAndRightSwapInRTL") {
          return JSON.stringify({ value: true });
        }
        if (op === "localeIdentifier") {
          return JSON.stringify({ value: navigator.language.replace("-", "_") });
        }
        if (op === "safeArea") {
          const probe = document.createElement("div");
          probe.style.cssText =
            "position:fixed;visibility:hidden;pointer-events:none;padding:env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left)";
          document.documentElement.appendChild(probe);
          try {
            const style = getComputedStyle(probe);
            return JSON.stringify({
              value: {
                paddingTop: parseFloat(style.paddingTop),
                paddingRight: parseFloat(style.paddingRight),
                paddingBottom: parseFloat(style.paddingBottom),
                paddingLeft: parseFloat(style.paddingLeft)
              }
            });
          } finally {
            probe.remove();
          }
        }
        return;
      }
      return JSON.stringify({
        os: "web",
        version: navigator.userAgent,
        width: screen.width,
        height: screen.height,
        window: { width: window.innerWidth, height: window.innerHeight },
        scale: devicePixelRatio,
        fontScale: 1
      });
    }
  };
}
