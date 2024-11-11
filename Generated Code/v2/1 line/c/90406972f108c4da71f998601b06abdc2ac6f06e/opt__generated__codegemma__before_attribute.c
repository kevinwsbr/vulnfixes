Magick::Image image;
// Load image here...

// Set image type to PaletteType
image.transformImage(Magick::PaletteType);

// Check if transformation was successful
if (image.isImageType(Magick::PaletteType)) {
  // Transformation successful
} else {
  // Transformation failed
}
