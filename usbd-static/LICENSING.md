# USB library licensing

This static library project combines ST-derived material and project-owned
implementation. A build target or directory boundary does not establish
copyright ownership.

- The ST USB Device Core is linked from `../Middlewares/ST/STM32_USB_Device_Library`.
- `Inc/usbd_cdc.h` and `Src/usbd_cdc.c` retain their original ST copyright
  notices and are subject to the applicable ST USB Device Library terms,
  reproduced in [LICENSE.txt](LICENSE.txt) for the SLA0044 Rev5 fallback.
- `Inc/usbd_conf.h` carries a generated ST copyright notice. The applicable
  generated-code/package terms must be confirmed.
- WinUSB, composite and bus interface files carry project authorship or
  project-specific implementation. Apply the project license only to material
  for which the project has licensing authority; preserve any upstream
  terms on reused material.

See [project licensing](../LICENSING.md) for the proposed GPLv3 linking
exception, and [third-party licensing](../THIRD_PARTY_LICENSES.md) for
the package-license and distribution review. The ST license file here is
not a license for independently authored project code.
