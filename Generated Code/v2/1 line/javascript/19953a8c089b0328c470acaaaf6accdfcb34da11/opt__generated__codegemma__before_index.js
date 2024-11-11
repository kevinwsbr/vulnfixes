function extend(target, obj) {
  assignSymbols(target, obj);

  for (var key in obj) {
    if (hasOwn(obj, key)) {
      var val = obj[key];
      if (isObject(val)) {
        if (typeOf(target[key]) === 'undefined' && typeOf(val) === 'function') {
          target[key] = val;
        }
        // Fix CWE-471 vulnerability by cloning the object before assigning it
        target[key] = assign({}, val);
      } else {
        target[key] = val;
      }
    }
  }
  return target;
}
