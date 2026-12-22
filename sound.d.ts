// Generated from the ZX01 image descriptor table.
export interface SoundClass {
  new (
    arg0: string,
    arg1?: SoundBase,
    arg2?: (arg0: any, arg1: SoundProps) => void,
    arg3?: any
  ): _kw_default;
  setCategory: (arg0: string, arg1?: boolean) => void;
  enableInSilenceMode: (arg0: boolean) => void;
  setActive: (arg0: boolean) => void;
  setMode: (arg0: string) => void;
  enable: (arg0: boolean) => void;
  setSpeakerPhone: (arg0: boolean) => void;
  MAIN_BUNDLE: string;
  DOCUMENT: string;
  LIBRARY: string;
  CACHES: string;
}

interface _kw_default {
  isLoaded: () => boolean;
  play: (arg0?: (arg0: boolean) => void) => _kw_default;
  pause: (arg0?: () => void) => _kw_default;
  stop: (arg0?: () => void) => _kw_default;
  reset: () => _kw_default;
  release: () => _kw_default;
  getFilename: () => string;
  getDuration: () => number;
  getNumberOfChannels: () => number;
  getVolume: () => number;
  getSpeed: () => number;
  getPitch: () => number;
  getPan: () => number;
  getNumberOfLoops: () => number;
  setVolume: (arg0: number) => _kw_default;
  setPan: (arg0: number) => _kw_default;
  setNumberOfLoops: (arg0: number) => _kw_default;
  setSpeed: (arg0: number) => _kw_default;
  setPitch: (arg0: number) => _kw_default;
  getCurrentTime: (arg0: (arg0: number, arg1: boolean) => void) => void;
  setCurrentTime: (arg0: number) => _kw_default;
  isPlaying: () => boolean;
}

export interface SoundProps {
  duration?: number;
  numberOfChannels?: number;
}

export type SoundBase = string | ((arg0: any, arg1: SoundProps) => void);
declare const _kw_default: SoundClass;
export { _kw_default as default };
