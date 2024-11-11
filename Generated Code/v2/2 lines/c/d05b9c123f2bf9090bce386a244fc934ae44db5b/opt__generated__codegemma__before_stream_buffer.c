// Initialize a new stream buffer
StreamBuffer_t xStreamBuffer;
prvInitialiseNewStreamBuffer(&xStreamBuffer, pucBuffer, xBufferSizeBytes, xTriggerLevelBytes, ucFlags);

// Send data to the buffer
xStreamBufferSend(&xStreamBuffer, pucData, xCount);

// Read data from the buffer
uint8_t pucData[xCount];
xStreamBufferReceive(&xStreamBuffer, pucData, xCount);
