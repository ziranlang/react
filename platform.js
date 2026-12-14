// Browser host interface. The renderer supplies the window's own viewport.
export function prepare() {
  return {
    callValue(request) {
      if (request === "document") {
        return document;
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
    call: () =>
      JSON.stringify({
        os: "web",
        version: navigator.userAgent,
        width: screen.width,
        height: screen.height,
        window: { width: window.innerWidth, height: window.innerHeight },
        scale: devicePixelRatio,
        fontScale: 1
      })
  };
}
