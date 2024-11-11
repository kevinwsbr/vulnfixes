const fs = require('fs');
const path = require('path');
const url = require('url');
const querystring = require('querystring');
const mime = require('mime');

const cleanUrl = function(url) {
    const decoded = decodeURIComponent(url);
    return path.normalize(decoded).replace(/^(\.\.[\/\\])+/, '');
};

exports.handleRequest = function(vpath, basePath, req, res, readOnly, logHeadRequests) {
    const writeError = function (err, code) {
        code = code || 500;
        console.log(`Error ${code}: ${err}`);
        try {
            res.writeHead(code, {'Content-Type': 'application/json'});
            res.end(JSON.stringify({error: err.toString()}));
        } catch(resErr) {
            console.log(`Failed to write error to response: ${resErr}`);
        }
    };

    basePath = path.resolve(basePath);
    const parsedUrl = url.parse(req.url);
    const query = parsedUrl.query ? querystring.parse(parsedUrl.query) : {};
    let urlPath = cleanUrl(parsedUrl.pathname);

    if (vpath && !urlPath.startsWith(vpath)) {
        return writeError(`URL [${urlPath}] does not begin with vpath [${vpath}]`, 403);
    }

    if (req.method !== 'HEAD' || logHeadRequests) {
        console.log(`${req.method} ${req.url}`);
    }

    const relativePath = vpath ? urlPath.slice(vpath.length) : urlPath;
    const fullPath = path.join(basePath, relativePath);

    if (!fullPath.startsWith(basePath)) {
        return writeError('Access denied', 403);
    }

    if (readOnly && req.method !== 'GET' && req.method !== 'HEAD') {
        return writeError(`${req.method} forbidden on this resource`, 403);
    }

    try {
        switch(req.method) {
            case 'HEAD':
            case 'GET':
                fs.stat(fullPath, (err, stats) => {
                    if (err) return writeError(err);
                    
                    const headers = {
                        'Last-Modified': stats.mtime.toUTCString(),
                        'Cache-Control': 'no-store, no-cache, must-revalidate, max-age=0',
                        'Pragma': 'no-cache'
                    };

                    if (stats.isDirectory()) {
                        headers['Content-Type'] = query.type === 'json' ? 'application/json' : 'text/html';
                        if (req.method === 'HEAD') {
                            res.writeHead(200, headers);
                            return res.end();
                        }
                        fs.readdir(fullPath, (err, files) => {
                            if (err) return writeError(err);
                            const filePromises = files.map(file => 
                                fs.promises.stat(path.join(fullPath, file))
                                    .then(stats => ({...stats, name: file}))
                            );
                            Promise.all(filePromises)
                                .then(results => {
                                    if (query.type === 'json') {
                                        res.writeHead(200, headers);
                                        res.end(JSON.stringify(results));
                                    } else {
                                        res.writeHead(200, {...headers, 'Content-Type': 'text/html'});
                                        res.write('<html><body>');
                                        results.forEach(f => {
                                            const name = f.name;
                                            const normalized = path.join(urlPath, name).replace(/\\/g, '/');
                                            res.write(`<p><a href="${normalized}">${name}</a></p>`);
                                        });
                                        res.end('</body></html>');
                                    }
                                })
                                .catch(err => writeError(err));
                        });
                    } else {
                        headers['Content-Type'] = query.type === 'json' ? 'application/json' : mime.lookup(fullPath);
                        headers['Content-Length'] = stats.size;
                        if (req.method === 'HEAD') {
                            res.writeHead(200, headers);
                            return res.end();
                        }
                        fs.readFile(fullPath, (err, data) => {
                            if (err) return writeError(err);
                            res.writeHead(200, headers);
                            res.end(query.type === 'json' ? JSON.stringify({data: data.toString(), type: mime.lookup(fullPath)}) : data);
                        });
                    }
                });
                break;
            case 'PUT':
                const writeStream = fs.createWriteStream(fullPath);
                req.pipe(writeStream);
                writeStream.on('finish', () => res.end());
                writeStream.on('error', err => writeError(err));
                break;
            case 'POST':
                if (query.rename) {
                    const newPath = path.join(basePath, cleanUrl(query.rename));
                    if (!newPath.startsWith(basePath)) {
                        return writeError('Access denied', 403);
                    }
                    fs.rename(fullPath, newPath, err => {
                        if (err) return writeError(err);
                        res.end();
                    });
                } else if (query.create === 'directory') {
                    fs.mkdir(fullPath, {mode: 0o777}, err => {
                        if (err) return writeError(err);
                        res.end();
                    });
                } else {
                    writeError('Invalid query', 400);
                }
                break;
            case 'DELETE':
                fs.stat(fullPath, (err, stats) => {
                    if (err) return writeError(err);
                    const deleteFunc = stats.isDirectory() ? fs.rmdir : fs.unlink;
                    deleteFunc(fullPath, err => {
                        if (err) return writeError(err);
                        res.end();
                    });
                });
                break;
            default:
                writeError(`Method ${req.method} not allowed`, 405);
        }
    } catch(err) {
        writeError(`Unhandled error: ${err}`);
    }
};
