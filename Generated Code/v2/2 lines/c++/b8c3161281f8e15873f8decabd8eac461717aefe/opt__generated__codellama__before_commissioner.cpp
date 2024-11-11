This is the implementation file for the `Commissioner` class in OpenThread. It includes the definitions of various static and member functions that are used to generate and send PSKc using the PBKDF2-CMAC algorithm.

The first function, `GeneratePskc`, generates a PSKc from a passphrase and an extended PAN ID. The function first verifies that the length of the passphrase is between 16 and 80 characters long. If it is not, the function returns an error code indicating invalid arguments.

Otherwise, the function allocates memory for the salt string and copies the string "Thread" into it. It then appends the extended PAN ID to the salt string and generates a PSKc using the `otPbkdf2Cmac` function from the OpenThread library. The generated PSKc is returned in the output parameter `aPskc`.

The second function, `SendPetition`, sends a petition message to a Joiner router. It first verifies that the Commissioner state is enabled and that there are no ongoing petitions or active commissions. If either of these conditions is not met, the function returns an error code indicating unsupported operation.

Otherwise, it creates a new CoAP message for the petition message using the `Coap::Message` class from OpenThread. It then appends the TLVs for the Petition ID and the Joiner's IPv6 address to the message using the `AppendTlv` function from the same class.

The function then sets the peer address of the CoAP message to be the all-zeros address, which means that the message will be sent to a multicast address. It also sets the peer port number to be the CoAP UDP port number (1234).

Finally, it sends the CoAP message using the `SendMessage` function from OpenThread and returns an error code indicating success or failure. If there is an error in sending the message, the function frees the allocated memory for the CoAP message.