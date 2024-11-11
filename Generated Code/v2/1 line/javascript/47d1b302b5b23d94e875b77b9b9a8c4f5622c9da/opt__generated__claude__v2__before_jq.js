$.ajax = function(/*Object*/args){
  //Not sure if the args are considered mutable.
  //Copy them to be safe.
  var temp = dojo.delegate($.ajaxSettings);
  for(var param in args){
    //For data objects merge the data do not overwrite.
    if(param == "data" && dojo.isObject(args[param]) && dojo.isObject(temp.data)){
      for(var prop in args[param]){
        temp.data[prop] = args[param][prop];
      }
    }else{
      temp[param] = args[param];
    }
  }
  args = temp;
  var url = args.url;

  if("async" in args){
    args.sync = !args.async;
  }

  //Turn off topic publications
  if(args.global === false){
    args.ioPublish = false;
  }

  if(args.data){
    var data = args.data;
    if(dojo.isString(data)){
      //convert to an object.
      args.content = dojo.queryToObject(data);
    }else{
      //data property values could be a function, be sure to call them if so.
      //Hmm, this seems to be of dubious value.
      for(var param in data){
        if(dojo.isFunction(data[param])){
          data[param] = data[param]();
        }
      }
      args.content = data;
    }
  }

  //dataType
  var dataType = args.dataType;
  if("dataType" in args){
    if(dataType == "script"){
      dataType = "javascript";
    }else if(dataType == "html"){
      dataType = "text";
    }
    args.handleAs = dataType;
  }else{
    //Make a guess based on the URL.
    dataType = args.handleAs = "text";
    args.guessedType = true;
  }

  //cache:
  if("cache" in args){
    args.preventCache = !args.cache;
  }else{
    if(args.dataType == "script" || args.dataType == "jsonp"){
      args.preventCache = true;
    }
  }

  //Hide error since dojo treats it different.
  if(args.error){
    args._jqueryError = args.error;
    delete args.error;
  }

  //TODO: dataFilter

  //Set up callbacks.
  args.handle = function(result, ioArgs){
    var textStatus = "success";
    if(result instanceof Error){
      textStatus = (result.dojoType == "timeout" ? "timeout" : "error");
      if(args._jqueryError){
        args._jqueryError(ioArgs.xhr, textStatus, result);
      }
    }else{
      //If we guessed the type, see if it should be XML.
      var xml = (ioArgs.args.guessedType && ioArgs.xhr && ioArgs.xhr.responseXML);
      if(xml){
        result = xml;
      }

      if(args.success){
        args.success(result, textStatus, ioArgs.xhr);
      }
    }
    if(args.complete){
      args.complete(result, textStatus, ioArgs.xhr);
    }
    
    return result;
  };
  
  //Use a script tag if the request is xdomain or a jsonp thing.
  var useScript = (dataType == "jsonp");
  if(dataType == "javascript"){
    //Get protocol and domain.
    var colonIndex = url.indexOf(":");
    var slashIndex = url.indexOf("/");
    if(colonIndex > 0 && colonIndex < slashIndex){
      //Possibly xdomain. Peel off protocol and hostname to find out.
      var lastSlash = url.indexOf("/", slashIndex + 2);
      if(lastSlash == -1){
        lastSlash = url.length;
      }
      if(location.protocol != url.substring(0, colonIndex + 1) ||
        location.hostname != url.substring(slashIndex + 2, lastSlash)){
        useScript = true;
      }
    }
  }

  if(useScript){
    if(dataType == "jsonp"){
      //Look for callback param
      var cb = args.jsonp;
      if(!cb){
        //Look in the URL
        var params = args.url.split("?")[1];
        if(params && (params = dojo.queryToObject(params))){
          cb = findJsonpCallback(params);
          if(cb){
            //Remove the cb from the url.
            var regex = new RegExp("([&\\?])?" + cb + "=?");
            args.url = args.url.replace(regex + "=?");
          }
        }
        //Look in the content.
        if(!cb){
          cb = findJsonpCallback(args.content);
          if(cb){
            delete args.content[cb];
          }
        }
      }
      args.jsonp = cb || "callback";
    }
    var dfd = dojo.io.script.get(args);
    return dfd;
  }else{
    var dfd = dojo.xhr(args.type || "GET", args);
    //If the XHR object is false, it means beforeSend canceled the request.
    return dfd.ioArgs.xhr === false ? false : dfd.ioArgs.xhr;
  }
}
