// Generated from the ZX01 image descriptor table.
export interface AsyncStorage {
  getItem: (arg0: string) => Promise<StorageText>;
  setItem: (arg0: string, arg1: string) => Promise<void>;
  removeItem: (arg0: string) => Promise<void>;
  getMany: (arg0: string[]) => Promise<StorageItems>;
  setMany: (arg0: StorageEntries) => Promise<void>;
  removeMany: (arg0: string[]) => Promise<void>;
  getAllKeys: () => Promise<string[]>;
  clear: () => Promise<void>;
  mergeItem: any;
  multiGet: any;
  multiSet: any;
  multiRemove: any;
  multiMerge: any;
}

export interface StorageEntries {
  [entry: string]: string;
}

export interface StorageItems {
  [item: string]: StorageText;
}

export type StorageText = string | null;
declare const _kw_default: AsyncStorage;
export { _kw_default as default };
