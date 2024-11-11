#include <Magick++.h>

int main() {
  // Register the XCF image format
  Magick::RegisterXCFImage();

  // Read an XCF file
  Magick::Image image("image.xcf");

  // Display the image
  image.display();

  return 0;
}
