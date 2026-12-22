// Generated from the ZX01 image descriptor table.
export interface WebViewProps {
  source:
    | { html: string; baseUrl?: string }
    | { uri: string; headers?: Record<string, string> };
  javaScriptEnabled?: boolean;
  style?: any;
  ref?: any;
  testID?: string;
  onLoadStart?: (arg0: {
    nativeEvent: { url: string; loading: boolean; description?: string };
  }) => any;
  onLoad?: (arg0: {
    nativeEvent: { url: string; loading: boolean; description?: string };
  }) => any;
  onError?: (arg0: {
    nativeEvent: { url: string; loading: boolean; description?: string };
  }) => any;
  onLoadEnd?: (arg0: {
    nativeEvent: { url: string; loading: boolean; description?: string };
  }) => any;
}

export interface WebViewHandle {
  reload: () => void;
  stopLoading: () => void;
}

declare const _kw_default: any;
export { _kw_default as default };

export declare function WebView(arg0: WebViewProps): any;
