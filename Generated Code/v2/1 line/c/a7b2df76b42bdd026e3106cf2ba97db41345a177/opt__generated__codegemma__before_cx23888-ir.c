**cx23888 IR driver:**

**Description:**

The `cx23888_ir_driver` is a Linux kernel driver for the Xilinx CX23888 IR transceiver and receiver. It provides support for IR transmission and reception, including RC-5 protocol support.

**Key Features:**

- Supports pulse width modulation (PWM) for IR transmission.
- Supports receive mode with FIFO buffer for storing received IR data.
- Supports interrupt handling for receiving IR data.
- Provides API functions for setting and getting IR parameters, such as carrier frequency, duty cycle, and interrupt configuration.

**Functions:**

- `cx23888_ir_probe()`: Initializes the IR subdevice and registers it with the Linux kernel.
- `cx23888_ir_remove()`: Unregisters the IR subdevice and frees allocated resources.

**Parameters:**

- `start_min_width`: Minimum width of a start bit in microseconds.
- `carrier_range_lower`: Lower frequency of the RC-5 carrier in kilohertz.
- `carrier_range_upper`: Upper frequency of the RC-5 carrier in kilohertz.

**Configuration:**

- `default_rx_params`: Default IR receiver parameters.
- `default_tx_params`: Default IR transmitter parameters.

**Usage:**

The `cx23888_ir_driver` can be used by applications to send and receive IR signals. The driver provides APIs for setting up the IR parameters, sending IR data, and receiving IR data.

**Additional Notes:**

- The driver assumes that the `cx23885_driver` is loaded and initialized.
- The driver supports interrupt handling, but the application is responsible for registering interrupt handlers.
- The driver does not support advanced IR features such as multiple carriers or data types.

**Conclusion:**

The `cx23888_ir_driver` is a complete and functional IR driver for the Xilinx CX23888 transceiver and receiver. It provides a comprehensive set of features for IR communication and simplifies the development of IR-based applications.