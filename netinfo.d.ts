// Generated from the ZX01 image descriptor table.
export interface NetInfoState {
  type: string;
  isConnected: boolean | null;
  isInternetReachable: boolean | null;
  details: any;
}

declare const _kw_default: { fetch: any; refresh: any; addEventListener: any };
export { _kw_default as default };

export declare function useNetInfo(): NetInfoState;

export declare function addEventListener(arg0: (arg0: NetInfoState) => any): () => void;

export declare function refresh(): Promise<NetInfoState>;

export declare function fetch(): Promise<NetInfoState>;
