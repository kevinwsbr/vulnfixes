'use strict';

const isPrimitive = require('is-primitive');
const assignSymbols = require('assign-symbols');
const typeOf = require('kind-of');

function assign(target/*, objects*/) {
  if (target === null || target === undefined) {
    target = Object.create(null);
  } else {
    target = Object(target);
  }
  const len = arguments.length;
  let i = 0;
  if (len === 1) {
    return target;
  }
  while (++i < len) {
    const val = arguments[i];
    if (val !== null && val !== undefined) {
      extend(target, val);
    }
  }
  return target;
}

function extend(target, obj) {
  assignSymbols(target, obj);

  for (const key in obj) {
    if (hasOwn(obj, key)) {
      const val = obj[key];
      if (isObject(val)) {
        if (typeOf(target[key]) === 'undefined' && typeOf(val) === 'function') {
          Object.defineProperty(target, key, {
            value: val,
            writable: false,
            configurable: false
          });
        } else {
          target[key] = assign(target[key] || {}, val);
        }
      } else {
        Object.defineProperty(target, key, {
          value: val,
          writable: false,
          configurable: false
        });
      }
    }
  }
  return target;
}

function isObject(obj) {
  return typeOf(obj) === 'object' || typeOf(obj) === 'function';
}

function hasOwn(obj, key) {
  return Object.prototype.hasOwnProperty.call(obj, key);
}

module.exports = Object.freeze(assign);
