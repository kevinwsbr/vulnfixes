var fs = require('fs');
var path = require('path');
var url = require('url');
var querystring = require('querystring');
var mime = require('mime');

var cleanUrl = function(url) { 
    return path.normalize(decodeURIComponent(url)).replace(/^(\.\.[\/\\])+/, '');
};

exports.handleRequest = function(vpath, basePath, req, res, readOnly, logHeadRequests) {    
    var writeError = function (err, code) { 
        code = code || 500;
        console.log('Error ' + code + ': ' + err);
        try {            
            res.statusCode = code;
            res.setHeader('Content-Type', 'application/json');
            res.end(JSON.stringify({error: err.toString()}));    
        } catch(resErr) {
            console.log('failed to write error to response: ' + resErr);
        }
    };

    basePath = path.resolve(basePath);
    var parsedUrl = url.parse(req.url);    
    var query = parsedUrl.query ? querystring.parse(parsedUrl.query) : {};
    var urlPath = cleanUrl(parsedUrl.pathname);
    
    if(vpath && !urlPath.startsWith(vpath)) {
        return writeError('URL does not begin with vpath', 403);
    }

    var relativePath = vpath ? path.join(basePath, urlPath.slice(vpath.length)) : path.join(basePath, urlPath);
    relativePath = path.normalize(relativePath);

    if (!relativePath.startsWith(basePath)) {
        return writeError('Access denied', 403);
    }

    if(req.method != 'HEAD' || logHeadRequests) {
        console.log(req.method + ' ' + req.url);
    }
    
    try {
        if(readOnly && req.method != 'GET' && req.method != 'HEAD') {
            return writeError(req.method + ' forbidden on this resource', 403);
        }

        switch(req.method) {
            case 'HEAD':
            case 'GET':
                handleGetRequest(relativePath, query, req, res, writeError);
                break;
            case 'PUT':
                handlePutRequest(relativePath, req, res, writeError);
                break;
            case 'POST':
                handlePostRequest(relativePath, query, basePath, vpath, req, res, writeError);
                break;
            case 'DELETE':
                handleDeleteRequest(relativePath, res, writeError);
                break;
            default:
                writeError('Method ' + req.method + ' not allowed', 405);
        }
    } catch(err) { 
        writeError('Unhandled error: ' + err);
    }
};

function handleGetRequest(relativePath, query, req, res, writeError) {
    fs.stat(relativePath, function(err, stats) {
        if(err) return writeError(err);
        
        setCommonHeaders(res, stats);
        
        if(stats.isDirectory()) {
            handleDirectoryGet(relativePath, query, res, writeError);
        } else {
            handleFileGet(relativePath, query, res, stats, writeError);
        }
    });
}

function handlePutRequest(relativePath, req, res, writeError) {
    var stream = fs.createWriteStream(relativePath);        
    stream.on('finish', function() { res.end(); });
    stream.on('error', writeError);
    req.pipe(stream);
}

function handlePostRequest(relativePath, query, basePath, vpath, req, res, writeError) {
    if(query.rename) {
        var newPath = path.join(basePath, cleanUrl(query.rename));
        if(vpath && !newPath.startsWith(path.join(basePath, vpath))) {
            return writeError('Renamed path must begin with vpath', 403);
        }
        fs.rename(relativePath, newPath, function(err) {
            if(err) return writeError(err);
            res.end();
        });
    } else if(query.create == 'directory') {
        fs.mkdir(relativePath, {mode: 0o777}, function(err) { 
            if(err) return writeError(err);
            res.end();
        });
    } else {
        writeError('Valid queries are rename=[new name] or create=directory', 400);
    }
}

function handleDeleteRequest(relativePath, res, writeError) {
    fs.stat(relativePath, function(err, stats) { 
        if(err) return writeError(err);
        
        var deleteFunction = stats.isDirectory() ? fs.rmdir : fs.unlink;
        deleteFunction(relativePath, function(err) {
            if(err) return writeError(err);
            res.end();
        });
    });            
}

function handleDirectoryGet(relativePath, query, res, writeError) {
    fs.readdir(relativePath, function(err, files) {
        if(err) return writeError(err);
        
        var results = [];
        var processFiles = function(files) {
            if(files.length === 0) {
                sendDirectoryResponse(query, res, results);
            } else {
                var file = files.shift();
                fs.stat(path.join(relativePath, file), function(err, stats) { 
                    if(err) return writeError(err);
                    results.push(Object.assign({name: file}, stats));
                    processFiles(files);
                });
            }
        };
        processFiles(files);
    });
}

function handleFileGet(relativePath, query, res, stats, writeError) {
    if(query.type == 'json' || query.dir == 'json') {
        res.setHeader('Content-Type', 'application/json');
        fs.readFile(relativePath, function(err, data) { 
            if(err) return writeError(err);
            res.end(JSON.stringify({ 
                data: data.toString(),
                type: mime.lookup(relativePath),
            })); 
        });
    } else {
        res.setHeader('Content-Type', mime.lookup(relativePath));
        res.setHeader('Content-Length', stats.size);
        fs.createReadStream(relativePath).pipe(res);
    }
}

function sendDirectoryResponse(query, res, results) {
    if(query.type == 'json' || query.dir == 'json') {
        res.setHeader('Content-Type', 'application/json');
        res.end(JSON.stringify(results));
    } else { 
        res.setHeader('Content-Type', 'text/html');
        res.write('<html><body>');
        results.forEach(function(file) {
            res.write(`<p><a href="${encodeURIComponent(file.name)}">${file.name}</a></p>`);
        });
        res.end('</body></html>');
    }
}

function setCommonHeaders(res, stats) {
    res.setHeader('Last-Modified', stats.mtime.toUTCString());
    res.setHeader("Expires", "Sat, 01 Jan 2000 00:00:00 GMT");
    res.setHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    res.setHeader("Cache-Control", "post-check=0, pre-check=0");
    res.setHeader("Pragma", "no-cache");
}
