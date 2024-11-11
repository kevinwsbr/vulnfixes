spi0 {
    compatible = "spi-gpio";
    #gpio-cells = <2>;
    mosi-gpios = <&gpio 12 0>;
    miso-gpios = <&gpio 13 0>;
    sclk-gpios = <&gpio 14 0>;
    cs-gpios = <&gpio 15 0>;
};
