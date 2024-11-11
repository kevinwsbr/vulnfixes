const fileSystemMiddleware = require('./file-system-middleware');

app.use('/files', fileSystemMiddleware);
