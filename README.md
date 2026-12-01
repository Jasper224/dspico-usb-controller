# DSPico USB Controller

DSPico USB Controller turns a Nintendo DS into a USB HID gamepad for a PC.

This version uses only BlocksDS and libnds. It does not use libtwl or any
libtwl components. It is built around a custom TinyUSB DCD driver that runs
directly on pure BlocksDS, making it distinct from the DSPico USB examples
from Gericom.

## Building

Initialize the TinyUSB submodule, then run `make` with BlocksDS installed:

```sh
git submodule update --init --recursive
make
```

This produces `hid_controller.nds`.

## References

- [DSPico USB examples](https://github.com/LNH-team/dspico-usb-examples)
- [BlocksDS input tutorial](https://blocksds.skylyrac.net/tutorial/basic/input/)
- [BlocksDS](https://blocksds.skylyrac.net/)

## License

This project's original code is licensed under the MIT License. See
[LICENSE](LICENSE).

The `libs/tinyusb` submodule is a separate project and retains its own license;
see `libs/tinyusb/LICENSE` after initializing the submodule.
