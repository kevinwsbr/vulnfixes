// Convert an HWB color string to an RGB string
const hwbColor = 'hwb(120, 50%, 70%)';
const rgbColor = cs.to.rgb(hwbColor);

// Convert an RGB color value to a hexadecimal string
const rgbaColor = [255, 0, 0, 0.5];
const hexColor = cs.to.hex(rgbaColor);
