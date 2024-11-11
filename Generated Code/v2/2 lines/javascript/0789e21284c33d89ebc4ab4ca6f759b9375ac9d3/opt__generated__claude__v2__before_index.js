/* MIT license */
const colorNames = require('color-name');
const swizzle = require('simple-swizzle');

const reverseNames = {};

// create a list of reverse color names
for (const name in colorNames) {
    if (Object.prototype.hasOwnProperty.call(colorNames, name)) {
        reverseNames[colorNames[name]] = name;
    }
}

const cs = module.exports = {
    to: {},
    get: {}
};

cs.get = function (string) {
    const prefix = string.substring(0, 3).toLowerCase();
    let val;
    let model;
    switch (prefix) {
        case 'hsl':
            val = cs.get.hsl(string);
            model = 'hsl';
            break;
        case 'hwb':
            val = cs.get.hwb(string);
            model = 'hwb';
            break;
        default:
            val = cs.get.rgb(string);
            model = 'rgb';
            break;
    }

    if (!val) {
        return null;
    }

    return {model: model, value: val};
};

cs.get.rgb = function (string) {
    if (!string) {
        return null;
    }

    const abbr = /^#([a-f0-9]{3,4})$/i;
    const hex = /^#([a-f0-9]{6})([a-f0-9]{2})?$/i;
    const rgba = /^rgba?\(\s*([+-]?\d+)\s*,\s*([+-]?\d+)\s*,\s*([+-]?\d+)\s*(?:,\s*([+-]?[\d.]+)\s*)?\)$/;
    const per = /^rgba?\(\s*([+-]?[\d.]+)%\s*,\s*([+-]?[\d.]+)%\s*,\s*([+-]?[\d.]+)%\s*(?:,\s*([+-]?[\d.]+)\s*)?\)$/;
    const keyword = /(\D+)/;

    const rgb = [0, 0, 0, 1];
    let match;
    let i;
    let hexAlpha;

    if (match = string.match(hex)) {
        hexAlpha = match[2];
        match = match[1];

        for (i = 0; i < 3; i++) {
            const i2 = i * 2;
            rgb[i] = parseInt(match.slice(i2, i2 + 2), 16);
        }

        if (hexAlpha) {
            rgb[3] = parseInt(hexAlpha, 16) / 255;
        }
    } else if (match = string.match(abbr)) {
        match = match[1];
        hexAlpha = match[3];

        for (i = 0; i < 3; i++) {
            rgb[i] = parseInt(match[i] + match[i], 16);
        }

        if (hexAlpha) {
            rgb[3] = parseInt(hexAlpha + hexAlpha, 16) / 255;
        }
    } else if (match = string.match(rgba)) {
        for (i = 0; i < 3; i++) {
            rgb[i] = parseInt(match[i + 1], 10);
        }

        if (match[4]) {
            rgb[3] = parseFloat(match[4]);
        }
    } else if (match = string.match(per)) {
        for (i = 0; i < 3; i++) {
            rgb[i] = Math.round(parseFloat(match[i + 1]) * 2.55);
        }

        if (match[4]) {
            rgb[3] = parseFloat(match[4]);
        }
    } else if (match = string.match(keyword)) {
        if (match[1] === 'transparent') {
            return [0, 0, 0, 0];
        }

        if (!Object.prototype.hasOwnProperty.call(colorNames, match[1])) {
            return null;
        }

        rgb.splice(0, 3, ...colorNames[match[1]]);
        rgb[3] = 1;

        return rgb;
    } else {
        return null;
    }

    for (i = 0; i < 3; i++) {
        rgb[i] = clamp(rgb[i], 0, 255);
    }
    rgb[3] = clamp(rgb[3], 0, 1);

    return rgb;
};

cs.get.hsl = function (string) {
    if (!string) {
        return null;
    }

    const hsl = /^hsla?\(\s*([+-]?(?:\d*\.)?\d+)(?:deg)?\s*,\s*([+-]?[\d.]+)%\s*,\s*([+-]?[\d.]+)%\s*(?:,\s*([+-]?[\d.]+)\s*)?\)$/;
    const match = string.match(hsl);

    if (match) {
        const alpha = parseFloat(match[4]);
        const h = (parseFloat(match[1]) + 360) % 360;
        const s = clamp(parseFloat(match[2]), 0, 100);
        const l = clamp(parseFloat(match[3]), 0, 100);
        const a = clamp(isNaN(alpha) ? 1 : alpha, 0, 1);

        return [h, s, l, a];
    }

    return null;
};

cs.get.hwb = function (string) {
    if (!string) {
        return null;
    }

    const hwb = /^hwb\(\s*([+-]?\d*[.]?\d+)(?:deg)?\s*,\s*([+-]?[\d.]+)%\s*,\s*([+-]?[\d.]+)%\s*(?:,\s*([+-]?[\d.]+)\s*)?\)$/;
    const match = string.match(hwb);

    if (match) {
        const alpha = parseFloat(match[4]);
        const h = ((parseFloat(match[1]) % 360) + 360) % 360;
        const w = clamp(parseFloat(match[2]), 0, 100);
        const b = clamp(parseFloat(match[3]), 0, 100);
        const a = clamp(isNaN(alpha) ? 1 : alpha, 0, 1);
        return [h, w, b, a];
    }

    return null;
};

cs.to.hex = function () {
    const rgba = swizzle(arguments);

    return (
        '#' +
        hexDouble(rgba[0]) +
        hexDouble(rgba[1]) +
        hexDouble(rgba[2]) +
        (rgba[3] < 1
            ? (hexDouble(Math.round(rgba[3] * 255)))
            : '')
    );
};

cs.to.rgb = function () {
    const rgba = swizzle(arguments);

    return rgba.length < 4 || rgba[3] === 1
        ? `rgb(${Math.round(rgba[0])}, ${Math.round(rgba[1])}, ${Math.round(rgba[2])})`
        : `rgba(${Math.round(rgba[0])}, ${Math.round(rgba[1])}, ${Math.round(rgba[2])}, ${rgba[3]})`;
};

cs.to.rgb.percent = function () {
    const rgba = swizzle(arguments);

    const r = Math.round(rgba[0] / 255 * 100);
    const g = Math.round(rgba[1] / 255 * 100);
    const b = Math.round(rgba[2] / 255 * 100);

    return rgba.length < 4 || rgba[3] === 1
        ? `rgb(${r}%, ${g}%, ${b}%)`
        : `rgba(${r}%, ${g}%, ${b}%, ${rgba[3]})`;
};

cs.to.hsl = function () {
    const hsla = swizzle(arguments);
    return hsla.length < 4 || hsla[3] === 1
        ? `hsl(${hsla[0]}, ${hsla[1]}%, ${hsla[2]}%)`
        : `hsla(${hsla[0]}, ${hsla[1]}%, ${hsla[2]}%, ${hsla[3]})`;
};

cs.to.hwb = function () {
    const hwba = swizzle(arguments);

    const a = '';
    if (hwba.length >= 4 && hwba[3] !== 1) {
        a = `, ${hwba[3]}`;
    }

    return `hwb(${hwba[0]}, ${hwba[1]}%, ${hwba[2]}%${a})`;
};

cs.to.keyword = function (rgb) {
    return reverseNames[rgb.slice(0, 3)];
};

// helpers
function clamp(num, min, max) {
    return Math.min(Math.max(min, num), max);
}

function hexDouble(num) {
    const str = num.toString(16).toUpperCase();
    return (str.length < 2) ? '0' + str : str;
}
