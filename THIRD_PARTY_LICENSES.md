# Third-party licensing

This inventory records the licensing baseline found in the AutoECUv2 source tree. It does not replace the original notices, authorize relicensing upstream material, or certify that every file has been reviewed.

| Component | Location | License and action |
| --- | --- | --- |
| STM32H7 HAL / LL | [Drivers/STM32H7xx_HAL_Driver](Drivers/STM32H7xx_HAL_Driver) | BSD-3-Clause fallback and STM32CubeH7 component designation; keep the [original license notice](Drivers/STM32H7xx_HAL_Driver/LICENSE.txt) and [full upstream BSD text](Drivers/STM32H7xx_HAL_Driver/COPYING). GPLv3-compatible under BSD terms. |
| ARM CMSIS Core | [Drivers/CMSIS](Drivers/CMSIS) | [Apache-2.0](Drivers/CMSIS/LICENSE.txt); GPLv3-compatible. |
| ST CMSIS Device | [Drivers/CMSIS/Device/ST/STM32H7xx](Drivers/CMSIS/Device/ST/STM32H7xx) | [Apache-2.0 fallback](Drivers/CMSIS/Device/ST/STM32H7xx/LICENSE.txt); GPLv3-compatible under Apache terms. |
| lwIP core | [Middlewares/Third_Party/LwIP](Middlewares/Third_Party/LwIP) | [BSD-3-Clause upstream COPYING](Middlewares/Third_Party/LwIP/COPYING), plus file-specific terms; preserve notices. |
| lwIP PPP | [src/netif/ppp](Middlewares/Third_Party/LwIP/src/netif/ppp) and associated headers/crypto | Multiple legacy licenses and acknowledgments; see below. Covered by the narrow project-side exception in [LICENSING.md](LICENSING.md). |
| ST USB Device Core | [Middlewares/ST/STM32_USB_Device_Library](Middlewares/ST/STM32_USB_Device_Library) | [SLA0044 Rev5 fallback](Middlewares/ST/STM32_USB_Device_Library/LICENSE.txt), subject to applicable package agreement. Not GPL-compatible without a project-side exception and independent authorization under ST's terms. |
| ST-derived CDC class and USB integration | [usbd-static](usbd-static), [CM4/USB_DEVICE](CM4/USB_DEVICE) | Preserve upstream notices. In particular `Src/usbd_cdc.c` and `Inc/usbd_cdc.h` carry ST copyright and refer to the ST USB Device license. See [USB licensing notes](usbd-static/LICENSING.md). |
| Generated/adapted ST startup, initialization and glue | CM4/Core, CM7/Core, Common/Src, linker files, lwip-static/Inc/lwipopts.h, USB_DEVICE and other generated files | Preserve ST notices; verify applicable CubeMX/CubeIDE package/template terms and distinguish project-owned changes. No blanket relicensing. |

## lwIP and PPP

The general lwIP BSD license is compatible with GPLv3. However, the bundled PPP source and headers have individual licenses. For example, `src/netif/ppp/ppp.c` contains a 1989 Carnegie Mellon University notice requiring attribution in distribution and advertising-related materials. Other PPP files such as `lcp.c` and `auth.c` require specific acknowledgments without the same advertising wording. Do not delete or normalize these notices. The GPL exception is limited to combining the identified PPP implementation with project-owned material; it does not remove the original obligations.

Examples of required notices (retain the actual full license blocks, not just these excerpts):

- This product includes software developed by Computing Services at Carnegie Mellon University (http://www.cmu.edu/computing/).
- This product includes software developed by Paul Mackerras <paulus@samba.org>.

For releases using the older Carnegie Mellon material, review and fulfill the additional documentation and advertising acknowledgment obligation unless a verified alternative grant removes it. Review other PPP and crypto headers, including the Australian National University, Marc Boucher, Global Election Systems, Google and other copyright holders.

## ST components

The checked-in ST component license notices defer to any applicable package license. The STM32CubeH7 product page lists additional terms by package version. Obtain and retain the actual applicable package agreement for the imported revisions; the CubeMX configuration baseline alone does not prove the exact provenance of each library file. The HAL and CMSIS fallback licenses are permissive, but they do not authorize ignoring applicable package conditions.

SLA0044 Rev5 clauses 4 and 5 limit the use of ST USB code to ST devices and prohibit subjecting it to Open Source Terms. The project-side linking exception in LICENSING.md addresses GPL-side compatibility only. Confirm independently that ST permits the proposed redistribution of the specific sources and linked firmware; if not, distribute only authorized portions with instructions to acquire the ST component separately, or replace it with a suitably licensed implementation. Merely moving files or adding a license exception cannot create permission from ST.

## Distribution checklist

- Keep all upstream copyright, license, acknowledgment, and warranty notices in source distributions.
- For binary firmware releases, reproduce applicable upstream notices and full license texts in accompanying materials, including the HAL, CMSIS, lwIP and PPP file-specific notices. Preserve any Apache NOTICE that applies; mark modified Apache files as required.
- Supply the AutoECUv2 GPLv3 license, LICENSING.md, NOTICE and corresponding source as required by GPLv3, and installation information where section 6 applies.
- Verify the applicable ST package license and permitted mode of distribution before shipping; do not represent the entire combined firmware as unrestricted GPLv3-only.
- Confirm rights to relicense contributions, review all file-specific terms and finish source-file notices before adopting the migration. This inventory is not yet a complete binary redistribution notice bundle.

## References

- [STM32CubeH7 package and versioned license documents](https://www.st.com/en/embedded-software/stm32cubeh7.html)
- [STM32 USB Device upstream license](https://github.com/STMicroelectronics/stm32-mw-usb-device/blob/master/LICENSE.md)
- [STM32H7 HAL upstream BSD text](https://github.com/STMicroelectronics/stm32h7xx-hal-driver/blob/master/LICENSE.md)
- [lwIP 2.2.1 upstream COPYING](https://github.com/lwip-tcpip/lwip/blob/STABLE-2_2_1_RELEASE/COPYING)
- [GNU list of licenses](https://www.gnu.org/licenses/license-list.html)
- [Apache/GPL compatibility](https://apache.org/licenses/GPL-compatibility.html)
