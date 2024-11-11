'use strict';

const isPrimitive = require('is-primitive');
const assignSymbols = require('assign-symbols');
const typeOf = require('kind-of');

function assign(target, ...objects) {
  target = target || {};
  if (objects.length === 0) {
    return target;
  }
  for (const val of objects) {
    if (isPrimitive(target)) {
      target = val;
    }
    if (isObject(val)) {
      extend(target, val);
    }
  }
  return target;
}

function extend(target, obj) {
  assignSymbols(target, obj);

  for (const key of Object.keys(obj)) {
    if (Object.prototype.hasOwnProperty.call(obj, key)) {
      const val = obj[key];
      if (isObject(val)) {
        if (typeof target[key] === 'undefined' && typeof val === 'function') {
          target[key] = val;
        }
        target[key] = assign(target[key] || {}, val);
      } else {
        target[key] = val;
      }
    }
  }
  return target;
}

function isObject(obj) {
  return typeOf(obj) === 'object' || typeOf(obj) === 'function';
}

module.exports = assign;
