const untracker = [undefined, null];

const Assigner = function (delegate: (a: any, b: any) => any, useuntrack: boolean = true): (...args: any[]) => any {
  const assigner = (...args: any[]) => {
    return args.reduce((a, b) => {
      if (untracker.includes(a)) throw new TypeError(`can't convert ${String(a)} to object`);
      if (useuntrack && untracker.includes(b)) return a;
      Object.keys(Object(b)).forEach(key => {
        if (untracker.includes(a[key])) a[key] = b[key];
        else a[key] = delegate.call(undefined, a[key], b[key]);
      });
      return a;
    });
  };
  return assigner;
};

Assigner.count = (qty: number, delegate: (arg: any, ...args: any[]) => any) => {
  const assigner = (...receives: any[]) => {
    let group = receives.shift();
    if (untracker.includes(group)) throw new TypeError(`can't convert ${String(group)} to object`);
    
    let args = receives.splice(0, qty - 1);

    while (args.length) {
      const keys = new Set<string>();
      for (const arg of args) {
        for (const key of Object.keys(Object(arg))) {
          keys.add(key);
        }
      }

      for (const key of keys) {
        group[key] = delegate.call(undefined, group[key], ...args.map(arg => arg[key]));
      }

      args = receives.splice(0, qty - 1);
    }

    return group;
  };
  return assigner;
};

declare namespace Assigner {
  export type BasicTypes = string | number | symbol | bigint | object | boolean | Function;
  export type Types = BasicTypes | Types[];
  export type TypesWithExclude = BasicTypes | undefined | null | TypesWithExclude[];
}

export { Assigner };
