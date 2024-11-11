The WritePSDImage function is responsible for writing the PSD image to a file. The function uses the PSDInfo structure that contains various information about the PSD file, such as its version, depth, and color mode. It then iterates through each layer in the image list and writes the layer information to the output stream.

The function first writes the number of channels to the output stream. The number of channels is obtained from the "channel_count" field of the PSDInfo structure. This field is set by the ReadPSDImage function.

Next, the function writes the number of layers in the image list to the output stream. It does this by using the GetNumberImagesInList function and writing the return value to the output stream.

The function then iterates through each layer in the image list and calls the WritePSDChannels function to write the channel information for that layer. The function obtains a pointer to the current image and the offset to the start of the channel data for that image by using the GetNextImageInList and GetStringInfoDatum functions, respectively.

After writing the channel information for each layer, the function writes the total size of the PSD file to the output stream. This is obtained by adding up the sizes of the layer information and the user mask data. The PSD file also contains a section at the end that specifies the number of layers in the image.

Finally, the function calls the WriteBlobMSBSignedLong function to write the size of the PSD file to the output stream. The size is obtained by adding up the sizes of the layer information and the user mask data, which are stored in the "size" field of the PSDInfo structure.

The WritePSDImage function returns MagickTrue if all of the image channels are written successfully, otherwise MagickFalse.