'use strict';

const socketUser = require('./user');
const socketGroup = require('./groups');
const image = require('../image');
const meta = require('../meta');

const inProgress = new Map();

const uploads = module.exports;

uploads.upload = async function (socket, data) {
    const methodToFunc = {
        'user.uploadCroppedPicture': socketUser.uploadCroppedPicture,
        'user.updateCover': socketUser.updateCover,
        'groups.cover.update': socketGroup.cover.update,
    };
    if (!socket.uid || !data || !data.chunk || !data.params || !data.params.method || !methodToFunc[data.params.method]) {
        throw new Error('[[error:invalid-data]]');
    }

    if (!inProgress.has(socket.id)) {
        inProgress.set(socket.id, new Map());
    }
    const socketUploads = inProgress.get(socket.id);
    const { method } = data.params;

    if (!socketUploads.has(method)) {
        socketUploads.set(method, { imageData: '' });
    }
    socketUploads.get(method).imageData += data.chunk;

    try {
        const maxSize = data.params.method === 'user.uploadCroppedPicture' ?
            meta.config.maximumProfileImageSize : meta.config.maximumCoverImageSize;
        const size = image.sizeFromBase64(socketUploads.get(method).imageData);

        if (size > maxSize * 1024) {
            throw new Error(`[[error:file-too-big, ${maxSize}]]`);
        }
        if (socketUploads.get(method).imageData.length < data.params.size) {
            return;
        }
        data.params.imageData = socketUploads.get(method).imageData;
        const result = await methodToFunc[data.params.method](socket, data.params);
        socketUploads.delete(method);
        return result;
    } catch (err) {
        inProgress.delete(socket.id);
        throw err;
    }
};

uploads.clear = function (sid) {
    inProgress.delete(sid);
};
