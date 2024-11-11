(function(){
  var _old$ = dojo.global.$;
  var _oldJQuery = dojo.global.jQuery;

  var $ = dojo.global.$ = dojo.global.jQuery = function(){
    // Implementation details omitted for brevity
  };

  $.browser = {
    mozilla: dojo.isMoz,
    msie: dojo.isIE,
    opera: dojo.isOpera,
    safari: dojo.isSafari
  };
  $.browser.version = dojo.isIE || dojo.isMoz || dojo.isOpera || dojo.isSafari || dojo.isWebKit;

  $.ready = $.fn.ready = function(callback){
    dojo.addOnLoad(dojo.hitch(null, callback, $));
    return this;
  };

  $.prop = function(node, propCheck){
    if(dojo.isFunction(propCheck)){
      return propCheck.call(node);
    } else {
      return propCheck;
    }
  };

  $.className = {
    add: dojo.addClass,
    remove: dojo.removeClass,
    has: dojo.hasClass
  };

  $.makeArray = function(thing){
    if(typeof thing == "undefined"){
      return [];
    } else if(thing.length && !dojo.isString(thing) && !("location" in thing)){
      return dojo._toArray(thing);
    } else {
      return [thing];
    }
  };

  $.merge = function(ary1, ary2){
    var args = [ary1.length, 0].concat(ary2);
    ary1.splice.apply(ary1, args);
    return ary1;
  };

  $.each = function(list, cb){
    if(dojo.isArrayLike(list)){
      for(var i = 0; i < list.length; i++){
        if(cb.call(list[i], i, list[i]) === false){
          break;
        }
      }
    } else if(dojo.isObject(list)){
      for(var param in list){
        if(list.hasOwnProperty(param) && cb.call(list[param], param, list[param]) === false){
          break;
        }
      }
    }
    return this;
  };

  $.data = function(node, name, value){
    // Implementation details omitted for brevity
  };

  $.removeData = function(node, name){
    // Implementation details omitted for brevity
  };

  $.extend = function(){
    var args = arguments, finalObj;
    for(var i = 0; i < args.length; i++){
      var obj = args[i];
      if(obj && dojo.isObject(obj)){
        if(!finalObj){
          finalObj = obj;
        } else {
          for(var prop in obj){
            if(obj.hasOwnProperty(prop)){
              finalObj[prop] = obj[prop];
            }
          }
        }
      }
    }
    return finalObj;
  };

  $.noConflict = function(extreme){
    dojo.global.$ = _old$;
    if(extreme){
      dojo.global.jQuery = _oldJQuery;
    }
    return $;
  };

  $.isFunction = function(obj){
    return dojo.isFunction(obj) && typeof obj !== "object";
  };

  // Other methods and properties omitted for brevity

})();
