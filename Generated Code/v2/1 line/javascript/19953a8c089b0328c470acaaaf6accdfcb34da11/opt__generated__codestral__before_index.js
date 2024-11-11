'use strict';

var isPrimitive = require('is-primitive');
var assignSymbols = require('assign-symbols');
var typeOf = require('kind-of');

function assign(target/*, objects*/) {
  target = target || {};
  var len = arguments.length, i = 0;
  if (len === 1) {
    return target;
  }
  while (++i < len) {
    var val = arguments[i];
    if (isObject(val)) {
      extend(target, val);
    } else if (!isPrimitive(target)) {
      throw new Error('Cannot assign a primitive value to an object');
    }
  }
  return target;
}

// Rest of the code...
