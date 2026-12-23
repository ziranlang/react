export type WindowState = "active" | "background";

export declare function onWindowState(
  arg0: (arg0: WindowState | "focus" | "blur") => void
): () => void;

export declare function windowState(): WindowState;
