const assignDeep = require('assign-deep');

function assign(target/*, objects*/) {
  target = target || {};
  const len = arguments.length;
  if (len === 1) {
    return target;
  }

  for (let i = 1; i < len; i++) {
    const obj = arguments[i];

    // Check if the target object is a primitive type before extending it
    if (!isPrimitive(target)) {
      assignDeep(target, obj);
    } else {
      Object.assign(target, obj);
    }
  }

  return target;
}

/**
 * Shallow extend
 */
function extend(target, obj) {
  if (isPrimitive(target)) {
    assignDeep(target, obj);
  } else {
    Object.assign(target, obj);
  }
}

/**
 * Returns true if the object is a plain object or a function.
 */
function isObject(obj) {
  return typeof obj === 'object' || typeof obj === 'function';
}

/**
 * Returns true if the given `key` is an own property of `obj`.
 */
function hasOwn(obj, key) {
  return Object.prototype.hasOwnProperty.call(obj, key);
}

module.exports = assign;
