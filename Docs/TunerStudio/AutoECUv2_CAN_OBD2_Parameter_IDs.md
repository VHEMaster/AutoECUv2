# AutoECUv2 CAN and OBD2 parameter ID reference

Build `AutoECUv2_CAN_OBD2_Parameter_IDs.html` as a single English page that opens directly from disk. A calibrator should be able to find a parameter by its TunerStudio log name, copy the decimal ID into a binding and convert a hexadecimal CAN frame ID for the appropriate configuration field.

Use the [current HTML reference](AutoECUv2_CAN_OBD2_Parameter_IDs.html) for presentation and [TunerStudio_INI.md](TunerStudio_INI.md) for the controller definition. Rebuild the entire parameter table from the approved INI on each release.

## 1. Identify the release

Read `signature` and `iniVersion` from `[TunerStudio]`. Check the signature against the controller's complete `Q` response or the signature in `ECU/Communication/TunerStudio/Src/tunerstudio_protocol.c`. Resolve any mismatch before publishing.

Take the runtime tag beginning with `RT` from the signature. Preserve the revision text exactly, including trailing zeros. In the small heading, join `AutoECUv2`, the runtime tag and `TunerStudio` followed by the INI revision with spaced middle dots. Keep the HTML filename stable.

## 2. Build the parameter list

Read the INI using its original encoding. Preserve comments when parsing the runtime section. Treat quoted names and units as single fields even when they contain commas. Export HTML in UTF-8.

1. In `[OutputChannels]`, locate the FINAL value block. Each slot comment contains the slot number, packed hexadecimal ID, validity byte index and bit. Associate the comment with the following scalar F32 declaration. Capture its channel identifier, byte offset and unit.
2. Check the slot sequence against the FINAL block described in the INI header. Slots start at zero. The current layout places the first value immediately after the four-byte time counter. Each subsequent float advances by four bytes. The validity byte index is the integer quotient of the slot number divided by eight. The remainder selects the bit, starting at the least significant bit.
3. In `[Datalog]`, match the first argument of each `entry` to the channel identifier exactly. Use the quoted log label as the parameter name. Preserve case, spaces, slashes, instance numbers and direction. Resolve missing or conflicting labels in the INI before continuing.
4. Keep every FINAL slot in ascending slot order, including commands and inactive instances. Exclude the clock, packed validity fields, calculated aliases and effective IO channels outside the FINAL block. The runtime tag counts both FINAL and IO values, so derive the row count from the FINAL block alone.
5. Read the packed ID as an unsigned 32-bit integer. A slot number locates a value in the runtime image. A parameter ID identifies the binding in the ECU. Never derive an ID from a slot position, byte offset, CAN identifier or OBD2 PID.

Create one static table row per slot. Escape all INI text for HTML. Use these columns in order.

| Heading | Content |
| --- | --- |
| Parameter | Exact data log label |
| Decimal ID for INI | Unsigned decimal ID on a button, with no separators or prefix |
| HEX | Lowercase `0x` followed by eight uppercase hexadecimal digits, padded with leading zeros |
| Unit | Unit from the scalar declaration, blank when empty |
| OutputChannel | Exact identifier from the scalar declaration |

For a spot check, locate the CKP speed channel by its log label. Follow its identifier back to the scalar and slot comment. Confirm that the decimal button converts back to the hexadecimal ID on that same line.

## 3. Document the source and the packed address

Add a permanently available English explanation of the parameter ID and a “Where to find a parameter ID” section. Name the matching INI and show how to verify the controller signature. Trace the complete path from the quoted log label to the channel identifier, FINAL slot comment, packed ID and decimal binding field. Explain how to handle IO aliases without an ID. Include the exact Communication menu paths for CAN signals and OBD2 source selection.

Verify the layout against `ecu_config_parameter_id_t` in `ECU/Config/Common/Inc/config_common_types.h`. Check the resolver in `ECU/Config/Common/Src/config_common.c` and the factory mappings in `ECU/Config/Communication/Src/config_signals.c` and `config_obd2.c`. Provide these paths in the HTML so a reader can check the definitions independently. Confirm bit positions against actual IDs from the target build. C bitfield packing depends on the target ABI.

| Bits | Field | Interpretation |
| --- | --- | --- |
| 31–28 | entity | Family enum, starting with Device, Sensor, Module, Timing and CalcData in that order |
| 27 | supported | Binding flag, independent of live sample validity |
| 26 | read_write | Read is zero and Write is one. This selects a parameter list independently of CAN direction. |
| 25–21 | type | Component type within the family |
| 20–16 | instance | Zero-based instance index |
| 15–0 | parameter | Index in the selected parameter list |

For each static row, retain the type name from the nearest preceding FINAL family and type heading as a data attribute. Check that each family and type pair always resolves to the same name. Preserve the original five visible columns. Use this table as the single data source for the interactive tools. Scope search, counts and copy actions to the parameter table.

## 4. Build the interactive tools

Place a decoder, linked builder and bit diagram above the source notes. Open with CKP speed selected. Follow the notes with two worked examples, then the CAN converter and searchable parameter list. Include navigation links and keep the notes and examples readable without scripts.

- Accept unsigned decimal or hexadecimal with a 0x prefix. Trim outer whitespace. Validate the entire input and reject values above 4294967295. Show decimal, padded hex, exact channel name, OutputChannel and FINAL slot for a match.
- Extract each field by dividing by two to the power of its lowest bit, taking the integer part and reducing modulo two to the power of its width. Render 32 digits from bit 31 to bit 0, including leading zeros. Match each colored region to a table row with its range, name, decoded value and meaning.
- Distinguish unused zero, a clear supported flag, unknown IDs and malformed input. Decode well-formed unknown numbers without offering them as valid bindings. Clear stale matches and disable copying until the ID exists in the catalogue.
- Populate Entity, Type, Instance, Read / Write and Parameter in that order. Filter each selector by all preceding choices. Sort by stored numeric value and retain enough of the log label to distinguish similar quantities. On a parent change, select the first valid child at each subsequent level.
- Pack the selected fields by multiplying each by two raised to its lowest bit and summing the results with the supported bit set. Require an exact match in the catalogue. Keep the decoder and selectors synchronized. Clicking a decimal table button must still copy the value and also load that record in the decoder.
- Trace CKP speed to OBD2 Mode 01 PID 0C and compare the second ETC position command with its measured position. For each example, derive the label, channel, slot, ID in both bases and field values from the current definition. Add buttons to load the examples. If a channel disappears, replace the example with an available equivalent and recheck its destination.

## 5. Explain how to use the values

Use the browser title `AutoECUv2 · CAN / OBD2` and the heading `CAN Signals and OBD2`. Below the heading, explain where to paste the decimal parameter ID. Match the field captions in the current INI, including `ECU parameter ID (decimal)` for CAN signals and `Parameter ID 1–6` for OBD2. Explain that zero leaves an OBD2 binding unused. The PID handler and source policy determine which bindings it accepts.

Keep all styles, data and scripts in the file. The complete table must remain readable when scripts are disabled.

## 6. Convert CAN identifiers

Label the panel `CAN frame ID converter`. Provide a hexadecimal text input initially set to `100`, an 11-bit standard or 29-bit extended selector initially set to standard, and a live text result. Recalculate on load, input and format changes.

Trim outer whitespace and allow one optional case-insensitive `0x` prefix. Require at least one hexadecimal digit and reject signs, internal spaces, trailing characters and values outside the selected range. Clear the previous result on error and display `Invalid CAN ID`.

| Frame format | Accepted raw ID | Frame ID for messages, signals and routes | Filter ID |
| --- | --- | --- | --- |
| Standard | 0 through 0x7FF | Raw ID | Raw ID |
| Extended | 0 through 0x1FFFFFFF | Raw ID plus 2147483648 | Raw ID |

Display both results in unsigned decimal as `Frame ID` and `Filter ID`, separated by a middle dot. Avoid signed 32-bit conversions. Explain that hardware filters select the format separately. Keep the converter independent of the parameter buttons.

State the ECU perspective for RX and TX. Remind readers to match the message and signal identifiers, routes and filters. Describe zero-based bit and byte positions, the supported signal width and CAN FD payload sizes. Recheck these limits against the communication configuration when the firmware changes.

## 7. Implement search and copy

- Keep the search bar visible while scrolling. Start with all rows visible and display the visible count followed by a slash and the total.
- On every edit, trim the query, split on whitespace and compare without regard to case. Require every term to occur somewhere in the row. Search all five columns, including columns hidden on narrow screens. Preserve slot order. Clearing the query restores all rows.
- Copy only the button's decimal digits. Report `Copied` followed by the value after a successful copy. If clipboard access fails, open a manual copy prompt with the value prefilled. Restore the count on the next search.
- Use native keyboard-accessible controls with English accessible names. Provide visible focus feedback and a readable status area.

## 8. Match the layout

Center the page in a column up to 1100 px wide with 15 px padding. Use a system font at 16 px with 1.5 line spacing. Use a pale blue-gray page, dark blue text, a light teal converter panel and white controls. Give the table a navy header, white rows, fine horizontal rules and 14 px text. Use monospace digits on copy buttons.

At widths of 760 px or less, hide HEX and OutputChannel and reduce cell padding. Keep the parameter name, decimal button and unit visible. Let controls wrap. Include a mobile viewport declaration.

## 9. Verify before release

- Compare the rendered rows with the INI in slot order. Check each label, both representations of the ID, the unit and the channel identifier. Reject duplicate IDs, missing slots and orphaned comments. Review changed IDs against the previous release before reusing existing bindings.
- Open the file offline. Check the initial count, a multi-word search, an exact hexadecimal ID, a channel identifier, an unmatched query and clearing the search. Repeat on a narrow screen.
- Copy a decimal ID and compare the pasted text with the source value. Exercise the manual fallback with clipboard access denied.
- With input `100`, expect frame and filter values of 256 in standard mode. Extended mode must show 2147483904 and 256. Verify both upper bounds, one value above each, an empty input and malformed text.
- Recheck the runtime tag and INI revision even when the table is unchanged. Publish the HTML alongside the matching controller definition.
- Decode and rebuild every catalogue ID. Check each example button, unknown IDs, malformed input and switching from an invalid value to a valid builder selection. Confirm that filtering the parameter list leaves the bit diagram visible.
