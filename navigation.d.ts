// Generated from the ZX01 image descriptor table.
export interface Stack {
  Navigator: (arg0: {
    initialRouteName?: string;
    screenOptions?: any;
    children?: any;
  }) => any;
  Screen: (arg0: {
    name: string;
    initialParams?: any;
    options?: any;
    component: (arg0: any) => any;
  }) => any;
}

export interface NavigationState {
  routes: Route[];
  index: number;
  type: string;
}

export interface Route {
  name: string;
  key: string;
  params?: any;
}

export interface Navigation {
  navigate: (arg0: string, arg1?: any) => void;
  push: (arg0: string, arg1?: any) => void;
  replace: (arg0: string, arg1?: any) => void;
  goBack: () => void;
  pop: (arg0?: number) => void;
  popToTop: () => void;
  setParams: (arg0: any) => void;
  canGoBack: () => boolean;
  getState: () => NavigationState;
  getCurrentRoute: () => Route;
  isReady: () => boolean;
  reset: (arg0: { index?: number; routes: { name: string; params?: any }[] }) => void;
}

export declare function createNativeStackNavigator(): Stack;

export declare function useRoute(): any;

export declare function useNavigation(): any;

export declare function NavigationContainer(arg0: {
  ref?: any;
  onReady?: () => any;
  onStateChange?: (arg0: NavigationState) => any;
  children?: any;
}): any;
