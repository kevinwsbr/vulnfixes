// Convert RGBA to HEX
console.log(cs.to.hex(1, 0, 0, 1)); // "#FF0000"

// Convert RGB to RGB string (with alpha)
console.log(cs.to.rgb(1, 0, 0, 0.5)); // "rgba(255, 0, 0, 0.5)"

// Convert HSL to HSL string (with alpha)
console.log(cs.to.hsl(0, 100, 50, 0.7)); // "hsla(0, 100%, 50%, 0.7)"

// Convert HWBA to HWB string
console.log(cs.to.hwb(240, 100, 50, 0.5)); // "hwb(240deg, 100%, 50%, 0.5)"
