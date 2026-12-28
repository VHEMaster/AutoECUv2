# AutoECUv2 TunerStudio INI maintenance guide

Use the latest approved `AutoECUv2_Calibration_*.ini` for the target controller as the presentation reference. Keep an untouched copy for comparison. A file in this directory may describe an earlier controller layout. Check its signature before reusing any addresses.

Use the controller protocol for wire addresses and access rights, the target memory layout for field offsets, and the factory configuration for defaults. Use the approved INI for names, captions, order and display settings that still apply. When starting from an empty file, establish the page and runtime layouts first. Bind editors and dashboard controls only after their sources are known.

## 1. Identify the controller and the scope of the change

For offline work, obtain the signature from `ECU/Communication/TunerStudio/Src/tunerstudio_protocol.c`. On a connected controller, read the identification response with the `Q` command. Use the complete response as the INI signature, preserving case, spaces and punctuation. The signature identifies the communication layout. Keep the INI revision independent of it.

Read the definition revision from `iniVersion` in `[TunerStudio]`. Keep the value for an unchanged definition. On release, update the revision and filename together, preserving trailing zeros. Use `AutoECUv2_Calibration_<iniVersion>_RT<count>.ini` for the current signature format. The tag ends at the final digit. Do not append a feature name to the filename, header, signature or HTML reference. If a future controller changes its identification format, reconcile all four together.

Calculate the runtime count as FINAL values plus effective IO values. Exclude the time counter, validity bytes, aliases and display expressions. The count alone cannot identify the calibration layout. Compare the wire addresses, page lengths and field definitions even when the runtime tag is unchanged.

### Decide what changes

Identify each item by its function, scope, instance and direction. Include the role or physical component and the measured quantity. Distinguish actual values, targets and commands. A byte offset, caption or position in a list can change without changing the identity of the item.

| Situation | Action |
|---|---|
| A field moves | Keep semantic identifiers. Regenerate address-based hardware names and update all uses. Recalculate its address and any dependent validity references. |
| A role moves to another physical input | Keep the role binding. Check the effective value, units and axis captions. |
| A quantity changes meaning | Give it a new identifier. Review every previous use before switching it to the replacement. |
| A field disappears | Remove its dependents or bind them to an explicitly identified successor. Retire the identifier. |
| A new instance appears | Use the equivalent instance as the pattern. Change the instance in the source, label and conditions together. |
| Only presentation changes | Limit the edit to the requested controls or log columns. |

When the interface and presentation are unchanged, retain the original file byte for byte.

If the controller reports the expected signature but exposes an incompatible layout, resolve the discrepancy before distributing the INI. Two layouts can have the same number of channels and different meanings.

## 2. Preserve the INI format

- Write English captions and comments. Save the INI as Latin-1 without a byte order mark. Use a single-byte degree sign. Preserve the line endings of the working copy and the final newline. Use LF for new files. A Windows checkout may use CRLF. Avoid converting the whole file during an edit.
- Preserve existing identifiers, capitalization, whitespace, comments, ordering and numeric precision wherever the corresponding definition remains unchanged. Avoid renumbering unrelated controls.
- Preserve section order, indentation and line breaks from the approved INI. Keep command arrays on their original logical lines. Leave unrelated sections untouched.
- For a new file, start with `[TunerStudio]`, `[Constants]` and `[ConstantsExtensions]`. Follow with `[OutputChannels]`, `[GaugeConfigurations]`, `[Datalog]` and `[FrontPage]`. Insert `[ControllerCommands]` and `[EventTriggers]` before the menus. Finish with `[Menu]`, `[CurveEditor]`, `[TableEditor]` and `[UiDialogs]`.
- Keep the order of runtime values, dashboard controls and log columns independent. A change in one order does not imply a change in either of the others.

## 3. Define the TunerStudio wire protocol

Use the basic serial protocol without an extra packet envelope. Set both `queryCommand` and `versionInfo` to `Q`. Keep `iniSpecVersion` at 3.69 for this dialect and set `endianness` to `little` in `[Constants]`. Use the same page layout on USB VCP, TCP and direct RS-422. Only one transport owns a session at a time. Keep identification and version queries consistent with the controller. Expect the exact identification text without a terminating null byte.

- Read live data with `A` followed by offset and count.
- Read calibration RAM with `r` and write it with `w`. Send the four address bytes most significant first, followed by offset and count. Append the payload only for writes.
- Encode offset and count as unsigned 16-bit little-endian values. Keep the TunerStudio placeholders `%2o`, `%2c` and `%v` in transmission order.
- Set `blockingFactor` to the maximum supported payload in bytes. The current limit is 512 bytes. Keep it independent of total page length and runtime image length. Allow a request or response to span multiple transport transfers.
- Keep `noCommReadDelay` true and `tsWriteBlocks` on. Set `pageActivationDelay` and `interWriteDelay` to zero for immediate RAM access. Preserve the 1000 ms `blockReadTimeout` unless the transport requirements change. Avoid introducing a fixed delay after every cell edit.
- Expect exactly the requested number of bytes on reads. Writes return no payload. Read the current page before editing and verify each write by reading back the affected range. A successful RAM readback does not imply persistence or hardware reinitialization.

## 4. Build the calibration page list

Prepare one ordered list containing the page number, wire address, length, purpose, fields and access restrictions. Derive all page command lists from that same order. Number TunerStudio pages from one and controller indices and instances from zero.

Use the table and parameter registries in `ECU/Config/Calibration/Memory/Src/`. Read `calibration_memory_tables.c` for table mapping and `calibration_memory_parameters.c` for group ownership, access and page payloads. Resolve the actual indices from their declarations. Menu order and address order are independent. Recalculate page boundaries whenever a table, group or instance is added or removed.

Rebuild the introductory comments from the same layout. Identify the runtime boundaries, group address range, purpose of each page range, final index page and transfer limit. Record RAM edits, explicit storage commands, the need for readback, topology constraints and the absence of automatic hardware reinitialization. Include the CAN identifier convention, RX and TX perspective and the source of parameter IDs.

Keep common tables first, followed by bank tables, cylinder tables and parameter groups including component settings and storage policy. Follow with adaptation pages in group order, then instance order. Append the shared read-only index page last. Within each scope, preserve controller index order. Keep all tables for one instance together before advancing to the next instance.

Set `nPages` to the sum of common tables, all bank and cylinder table instances, all parameter groups, all assigned adaptation instances and one index page. A group at zero-based index `g` belongs to INI page `tablePageCount + g + 1`. A new parameter group moves the shared index page and all references to its page number while leaving its wire address unchanged. Ensure that `pageSize`, `pageReadCommand`, `pageChunkWrite` and `burnCommand` each contain exactly one entry for every page. Retain empty burn entries so subsequent entries stay aligned.

### Table pages

Use the base calibration map. Encode the scope in bits 31–28 (1 for common, 2 for bank, 3 for cylinder), the base map selection of zero in bits 27–24, the instance in bits 23–16 and the table index in bits 15–0. Resolve the storage index and both axis indices separately from the page number.

Read the page header and axis descriptions before defining arrays. Determine each offset from the transmitted page layout. Preserve reserved regions, source descriptions and unused array capacity.

| Header field | Rule |
|---|---|
| Type | Use 0 for failsafe, 1 for a curve, 2 for a surface and 255 for an absent table. |
| Cols and Rows | Use the active dimensions for display and editing. |
| Flags | Treat inherited and inactive tables as read-only. |
| Index, XIndex and YIndex | Use the resolved table and axis storage indices. |
| Requested and Resolved | Preserve the requested and effective map selections independently. |

In the current table protocol the header occupies 12 bytes. The first four fields are unsigned bytes. The three indices are unsigned 16-bit values and the final two map selections are unsigned bytes. Preserve both 32-byte source records after the header. The X, Y and Curve arrays each reserve 32 floats. Map reserves 32 × 32 floats. Their starting offsets are 76, 204, 332 and 460. Recalculate these offsets from the allocated capacities whenever the page layout changes. Changing the active dimensions alone must leave the offsets intact.

Declare each header field read-only and supply its factory default in ConstantsExtensions. Set `maximumElements` from the allocated capacities. Size X and Curve from Cols, Y from Rows and Map from Cols by Rows. Preserve packed row order. Use a nonzero fallback dimension of eight when a dimension is zero and the declared capacity permits it. Keep the editor disabled until the table is usable.

Keep the three-digit page number in table identifiers. Maintain a curve and a grid definition for each table page. Use the `calNNNLine` naming convention for curves, `rawNNNGrid` for grids and `rawNNNSurface` for surfaces. Here NNN is the zero-padded page number. Open the grid from the main menu for a surface. Keep the grid and surface identifiers distinct to prevent intermittent table flicker.

### Resolve axis sources

Bind a curve to X and Curve. Bind a grid to X, Y and Map. Resolve each live axis independently.

1. Read the axis source description. Identify the source family, role or parameter, instance mode and quantity before looking up a channel name.
2. Honor a fixed instance. For a current-bank source, use the table's bank. When a shared table needs a representative bank, use Bank 1. Preserve any explicit cylinder-to-bank mapping. Use the existing tracking convention for cylinder tables without a selectable bank.
3. Use the same live X channel in the curve and grid for a page. Use `axisPlaceholder` for an axis with no live tracking source. Keep a missing source visible as an unresolved issue during review.
4. Match the axis caption, units and plot range to the resolved quantity. Check both editors after a reassignment.

For **IAT Alpha MAF**, the source is bank mass air flow. The shared table therefore tracks `rtBank1MassAirFlow` in both editors. The global channel `rtGlobalMassAirFlow` has identical units and a different scope.

In each submenu, use the first condition for enablement and the second for visibility. Both conditions must check editor type and the configured bank or cylinder count where applicable. Require zero Flags only in the enablement condition. An inherited table for an active instance remains visible with editing disabled. Keep failsafe and absent tables out of both editors.

Keep the established top-level menu order. Insert new tables next to related functions. Keep each write within one active array. Refresh dependent pages after changing a shared axis.

### Table quantities, units and precision

Determine the physical meaning of X, Y and the result independently from their sources and consumers. Keep the Curve and Map result declarations identical in unit, scale, translation, editable range and precision. Match the curve column labels and the active grid title to those declarations. For an active surface, append the result and its unit followed by the two axis quantities in square brackets. For the alternative grid of a curve, keep the neutral Y input caption when no Y source exists.

For example, Startup Runup INJ Duration uses coolant temperature in °C on X and seconds on the result. Both result arrays use `s` with two decimals. The displayed curve label is `INJ runup duration (s)`. Keep the permitted storage range separate from the initial plot window. Apply the same unit check to the matching ignition table. Keep fuel mass in mg separate from injector time in microseconds. Identify dimensionless fractions and ratios in captions. Convert a fraction to percent only when the displayed unit and scale both require it. Preserve signed ranges for additive corrections and sufficient precision for small PID gains.

### Parameter pages

Use the dedicated address range beginning at `0x40000000`. Add the zero-based controller group index. Keep the complete transmitted page length, including reserved space and prefixes. Measure field offsets from the start of that page.

Derive the layout using the target ARM ABI with little-endian data and short enums. Include inter-field padding, alignment, trailing padding and the full stride of every repeated instance. Check each field against the transmitted region, which may start inside a larger structure. For a repeated component, add its zero-based instance times its full stride to the member offset within the first instance. Verify the final instance against the page length.

### Identify and present settings

- For named calibration fields, preserve the existing semantic name or the `p` prefix, group and two-digit ordinal. Allocate the next unused ordinal for a new numbered field. Keep retired ordinals reserved. For example, `pIgnition09` belongs to the primary group's advance correction even if a cylinder correction appears earlier in memory.
- For address-based component fields use `hw<group>p<offset>` with the decimal controller group index and decimal page-relative byte offset. Append `b<bit>` to distinguish controls sharing a storage word, using the actual zero-based bit position. Put the logical member path with zero-based instances in the preceding comment. When a layout changes, match by path and meaning first. Rebuild every reference, including dimensions, scale expressions, conditions, defaults and extension entries. A reused offset may now hold an unrelated setting.
- Cover every intended writable setting for each supported physical instance. Account for omitted fields during review. Leave padding, reserved bytes, internal state and derived values untouched. Bind array storage to its editor once. Keep the corresponding model selector and point count accessible in a dialog.
- Match width, signedness and scale to storage. For a selector, preserve the numeric values, bit range and ordering of the controller choices. Fill unused codes with `INVALID`. Keep a real disabled or unassigned choice at its actual value. For an eight-bit IO selector with `NONE` at 255, retain all 256 entries, including the gaps. Preserve neighboring bits on edits.
- Use engineering units and the limits accepted by the controller. Distinguish the editable range, the normal plot range and the gauge warnings. Display counts, steps, RPM and whole microseconds as integers. Use one decimal for ordinary temperatures and angles, two for typical pressure and fraction controls, and more only where the resolution requires it. Check that both extrema fit the control and that adjacent useful settings remain distinguishable. Preserve finer precision for small coefficients.

Leave STM32 peripheral initialization, multimap selection, generic table failsafe settings, interpolation limits and CalcData source policies outside the editor. Keep table metadata available for resolving the active editor. The explicit injection mass fallback and per-signal source override are separate writable settings.

### Organize menus and dialogs

Use `menu` for a top-level area, `subMenu` for a direct entry and one level of `groupMenu` followed by its `groupChildMenu` entries. Start a new group before changing the parent. In `[UiDialogs]`, keep captions short within the group and include the instance in the dialog title. Keep setup reachable when a component is disabled. Spell out “and” in menus and dialog titles. TunerStudio interprets an ampersand as a mnemonic marker. Preserve logical operators in expressions and established gauge category names.

Start with Parameters, Timings and Communication. Place IO Linkage before Sensors and the combined Modules and Devices menu. Follow with the separate General inputs, General outputs and Flex input menus. Keep calibration tables after these sections, starting with Air and fuel and Start and warmup. Retain the idle, actuator and trim groups in their approved order. Keep display order independent of page order.

### Engine topology and conditional controls

In Parameters → Engine, bind Banks and Cylinders to the writable configuration scalars `cfgBankCount` and `cfgCylinderCount`, followed by displacement. Use unsigned bytes with a lower limit of one and upper limits from the supported topology. The present limits are two banks and eight cylinders. Keep both the configured counts and the live channels `banksCount` and `cylindersCount`. Use the live channels for monitoring and logging.

Declare the entire supported capacity in the INI. Use the configured counts for editor visibility so offline edits work without a live sample. Test a one-based instance number against the appropriate count. Put the enable expression first and the visibility expression second. Repeat the count test in both positions. For example, Injector 5 uses `{cfgCylinderCount >= 5}` twice. Apply the following distinctions.

| Control | Visibility and access |
| --- | --- |
| Cylinder assignment | One dialog per cylinder with Bank, Position offset and Opposed cylinder. Gate the menu entry by cylinder count. Keep the bank selector available for reassignment. |
| Individual injection and ignition settings | Gate each injector dialog, per-cylinder correction, individual enable or disable field and cylinder output pin by cylinder count. Keep the group setup available. |
| IO Linkage and fuel sensor assignments | Gate the Bank 2 folder, all its children and the Bank 2 FPS and FTS fields by bank count. Keep Global, Common and Bank 1 available. |
| Bank and cylinder trims | Combine count and editor type in both conditions. Require zero table flags for editing only. Refresh controller metadata after changing topology. |
| Physical components, acquisition slots and diagnostic services | Use their own capacity and enable flags. A second sensor, device, knock channel or OBD2 service can exist on a single-bank engine. |

Changing a count changes which settings are shown. Preserve hidden data and the complete selector domains. Assign cylinders to valid banks before reducing the bank count. Change topology with the engine stopped. A visible control confirms only that its display condition is true. Changes to dependencies require a CalcData rebuild. A RAM write alone provides no guarantee of hardware or scheduler reinitialization.

### Engine models and power management

Keep engine model settings in Parameters. In Air model and reference, preserve the priority order and place each IAT correction beside its source. A None entry ends the priority list. Enable a correction only when its own model is selected. Keep the underlying VE and IAT table bindings stable when priorities change. Retain separate manifold and throttle blending models, filter stages and reference conditions.

Under Power management, place the shutdown strategy and physical accept time first. Group transition debounce times by the state being left. Within each group expose the destination states in controller order, omitting the diagonal. Preserve both directions of each transition and the full stored row stride. Convert microseconds to milliseconds with scale 0.001 and three decimal places for these controls.

### IO Linkage and physical components

Group assignments by Global, Common and bank, then by the available component families. Bind each field to the assigned physical instance or the controller's unassigned code. Common remains editable even though the runtime image reports only effective bank assignments. When two dialogs expose the same assignment, reference one constant in both places.

Keep physical instances independent of the active bank count. Place modules first and devices second under **Modules and Devices**. In each ETC group, place Hardware before Movement, PID, Below parking and Above parking. Keep the Stepper device's Hardware, Setup, voltage multiplier and speed curve together. Use the existing point-count guards. Remove duplicate ETC and Stepper entries from Parameters.

Keep General IO controller settings with the modules. Put channel-specific General inputs and General outputs in their respective menus. Within Flex input, finish one instance before starting the next. Place its base settings first, then channels, then sequencer. Omit the Status dialog and preserve the underlying layout.

### Timing groups and idle thresholds

Start Timings with Synchronization. Group crankshaft offset and phase synchronization together and give each camshaft its own dialog. Follow with Cylinder balance measurement angles and Knock window timing. Keep acquisition channel selection and individual slot enablement per knock channel. Enable each slot’s cylinder selector through its own switch.

Create a separate setup for every supported injection and ignition group, including its enable switch and mode. Start with Primary even for a single group. Derive the available groups from the controller. Keep hardware routing separate from the timing model.

- Under Injection - Primary, group static flow with its unit selector, reference pressure, density, nominal rail pressure, lag model, duty limits and mass corrections. Place fuel pressure and temperature controls, assignments, injection mass fallback and phase settings before the lag editors.
- In Fuel pressure and temperature, select the BPS, FPS and FTS roles supported by the timing model. Preserve a single Primary choice when that is all the firmware supports. In Fuel sensor assignments, bind global BPS and common and per-bank FPS and FTS to the same physical selectors used by IO Linkage. Keep the pressure model and fallback strategy separate from the injection mass fallback's validity and mass.
- Place the voltage lag curve, `Injector lag 2D - active dimensions` and `Injector lag 2D vs voltage and pressure` consecutively under the same injection group. Enable and show the curve when `injLagN >= 2`. Expose both 2D entries regardless of the selected model. Follow with pulse corrections, one injector dialog per configured cylinder and the active curve counts. Expose the phase reference edge, group correction, rate unit, rate, cylinder corrections and phase correction versus RPM in the phase controls. Include the individual injector switch and separate pulse and lag multipliers and offsets. Preserve the polarity of switches backed by disable flags, where zero means Enabled. Keep injection and ignition pin routing in the respective hardware groups after the timing models.

- For ignition, distinguish the group correction from each cylinder correction and output assignment. Bind earlier and later advance slew rates to separate fields in the same group. Expose their unit selector (`deg/s` or `deg/rev`). Provide saturation time versus voltage and the saturation multiplier versus RPM for each group.
- For Idle RPM Thr Flag L and H, use a fractional offset above target in both curve and grid. The controller compares measured RPM divided by target RPM with `1 + threshold`. At a target of 1000 RPM, 0 means 1000 RPM and 0.5 means 1500 RPM. Keep the deviation channel's validity bit. Its ratio requires valid RPM and a valid positive target. A neutral lookup value of 1 used internally by idle PID tables does not make an invalid sample valid.

### Embedded curves and fixed-stride grids

Keep embedded arrays on their owning parameter page. Use `[ConstantsExtensions]` for factory count defaults and `maximumElements` based on allocated capacity. Give both axes of a paired curve the same guarded length expression. Keep the next field at its full-capacity offset when the count changes. In `[CurveEditor]`, label both columns, set plot ranges in displayed units, bind the physical tracking channel where available and set `showTextValues` to true.

For injection and ignition curves, expose 4–16 active points. Stepper time and multiplier curves use 2–16. Keep the count controls accessible if a curve has fewer than two points. For WGCV, use independent fully open and fully closed PWM curves with 4–16 points and convert stored fractions to percent once. For WBO2, show resistance-to-temperature and pump-current-to-lambda curves for 2–32 points. For TPS geometry, use the fixed 32-point area curve in table mode and the position list via `array1D` in calculation mode.

For two-dimensional injector lag, open `lagGrid` in `[TableEditor]` with a distinct surface identifier. Display both complete 16-element axes and the full 16 × 16 array. Use voltage in V on X with `axisPlaceholder`, differential pressure in bar on Y with the group's mean injector pressure difference, and lag in microseconds on Z. Expose `lagCols` and `lagRows` separately, each from 4 to 16. The controller uses only the leading active rectangle. Preserve the inactive cells and the fixed row stride of 16 floats. For zero-based coordinates the element index is `16 × row + column` even when only four columns are active.

### Sensor conversion modes

Use one `Calc mode` selector per MAF, pressure or temperature instance. Its value selects both the signal and the conversion. Keep the controller's enum order. In Setup, expose enablement, the selector, input pin, boot time and any supported slew rate. Give each conversion its own settings and storage. Keep every supported conversion accessible regardless of the selected mode so an inactive table can be prepared before switching.

| Sensor | Active points per table | Additional modes beyond fixed-step voltage and reference voltage | Output |
|---|---|---|---|
| MAF | 8–256 | Frequency reference, voltage and frequency offset/gain | kg/h |
| Pressure | 4–32 | Frequency reference, voltage and frequency offset/gain, resistance reference | bar |
| Temperature | 8–32 | Resistance reference and calculated NTC | °C |

Use a stable sensor prefix, one-based instance and conversion name for each editor. For example, `sensMaf1VoltageStepCurve` uses `sensMaf1StepX` and tracks `rtMaf1InputValue`. Place Setup first, then each conversion dialog followed by its curve where applicable. Follow the mode order. Keep scalar settings before arrays on the page and preserve instance order within both blocks.

Use three decimals for MAF outputs, four for pressure and one for temperature. Use four for voltage reference points and two for frequency or resistance. Preserve the separate axis ranges of each family. For example, the pressure frequency plot spans 0–1000 Hz even though the stored input can cover a wider range.

Use the input limits of each mode in V, Hz or ohm. These limits define the accepted signal range. Keep them independent of the first and last calibration points. For linear conversions expose gain and offset separately for each signal. For calculated NTC expose calibration resistance in ohms, calibration temperature in °C and beta in K.

For each table, take the factory count from that instance and conversion. Preserve zero for an unused table. Show the permitted active range in the count caption. Use the stored count when it lies within that range and the family minimum as a preview length otherwise. A preview must leave the stored count unchanged. Use this same effective length `N` for both arrays and any dynamic plot bounds.

For reference tables bind the editable F32 input and output arrays from the same conversion. Track the physical input of that sensor instance. Check that the active input points follow the controller's interpolation order. Fixed-step voltage tables store only outputs, the count, the step and limits. Obtain their X values from the shared page below.

### Storage and adaptation pages

Derive policy offsets from the global storage configuration. Expose separate flags for adaptations, ordinary configuration and applied pairs. Default only the first flag to enabled. Keep the policy in its own parameter page.

Resolve each adaptive binding by scope, group and instance. Use the adaptation address type in the high nibble, the zero-based instance at bit 16 and the logical group in the low bits. Keep physical flash positions and storage slot indices out of command addresses.

Use the virtual header layout. Place a read-only U32 revision first, then F32 confirmation threshold and cell window scaled by 100 for percent display. Use the inheritance flag at byte 12. Preserve the binding fields. X begins at byte 20 and Y at 148. Reserve 32 floats per axis and expose only the active dimension. At byte 276 append four square arrays in row order. Each array occupies four bytes per cell.

- Display multiplicative deltas as percentages with zero as neutral. Use engineering units for additive corrections and counts for knock events.
- Make confirmation and both time arrays read-only. Scale confirmation by 100. Interpret total and confirmed time as U32 milliseconds with a scale of 0.001 and one decimal place in seconds.
- Show settings and four grids per binding. Group cylinders in sets of four and track the assigned bank for the charge axis. Use configured counts for visibility. Only offer inheritance where the base dimensions match.

Place global actions in **Adaptations → Commands**. Encode each controller command as a write to address `0x90000000` at offset zero. The eight-byte payload contains a little-endian U32 command followed by the internal logical address. Strip the wire prefix only from parameter addresses. Derive command values from the calibration command enumeration. Disable actions during a save and show command result, skipped groups, dirty state, flash result and progress.

Keep the active native burn list empty to prevent implicit flash writes. Provide the optional per-page command list as a comment. Only enable that list after disabling both `autoBurnOnCloseDialog` and `autoBurnOnPageChange` in the application properties. Provide explicit section saves and Burn All Changes regardless of this setting.

Append read-only revision words to both VE base pages. Compare each tracked page revision with its live counterpart using `triggeredPageRefresh`. Verify that applying a correction refreshes the base and residual maps and that changing a shared axis refreshes inherited grids. Check independent-axis rejection and unchanged data after rejection.

### Shared CM4 index page and fixed-step voltage

Append one 256-byte page at wire address `0x50000000`. Its read command is `r\x50\x00\x00\x00%2o%2c`. Use empty strings for its chunk-write and burn entries. CM4 generates each byte as the requested offset plus its position in the reply. This page consumes no parameter index, runtime slot, validity bit or log column.

1. Declare one `StepX` array per supported sensor instance on this page. Each is a U08 view starting at offset zero. The overlap is intentional. Share the index bytes while keeping the count and scale specific to each sensor. Keep the editable F32 output on the original sensor page.
2. Use the same guarded length as the output. Set `maximumElements` to the sensor capacity for both arrays. Give X the `noMsqSave` flag, mark it `readOnly` in `[ConstantsExtensions]` and mark `xBins` read-only in both editors. Avoid host-generated index arrays, per-element defaults and expressions based on raw array values.
3. Use the positive input step as the X scale and 1 otherwise, with zero translation. Leave the array unit empty. Use six decimals for X and eight for the step setting. Set the X upper limit to `maxStep × (capacity − 1)`.
4. With a positive step, label X `Voltage (V)`, track the instance's physical input and plot from 0 to `(N − 1) × input_step`. Point `i` has voltage `i × input_step`. Changing the count changes the endpoint while preserving the step. The low input limit adds no offset.
5. With a zero or negative step, show the alternative `Voltage - set input step` editor. Label X `Point index`, plot 0 through `N − 1` and use `axisPlaceholder`. Bind the same output array. Apply complementary step tests to both visibility and enablement so exactly one editor appears. Require a positive step before using this conversion.

### Communication pages and menus

Treat Communication as a set of editable RAM parameter groups. Build their pages in the order of the controller's group registry. Keep page ownership even when a dialog combines fields from different groups. Preserve the full storage stride for disabled services, unused array entries and reserved bytes. Derive addresses from the transmitted layout. Include the group wire address and logical path in a comment before each page.

Use the ECU's perspective throughout. Upstream lists are RX and downstream lists are TX. In the menu, start with the CAN controller, RX filters and signal service. For each direction, show messages, signals and CAN routes in that order, RX before TX. Follow with diagnostic routing, services, DoIP, transports and the OBD2 PID groups. Expose each allocated entry, including disabled entries. Number ordinary instances from one in captions. Use at least two digits for message, signal, route and filter numbers. Split message and signal lists into consecutive groups of at most 24 entries. Use inclusive bounds and truncate the final group at the actual capacity.

#### CAN controller, messages and signals

- Separate nominal and data bit rates. Gate the data rate and bit rate switching threshold on CAN FD. Preserve the hardware rate enums. Keep standard and extended remote-frame and unmatched-frame policies separate. Give each acceptance filter its action, match mode, ID type and two raw operands. The second operand represents an ID, range endpoint or mask according to the mode.
- In each message, expose enablement, Classic CAN or CAN FD, decimal frame ID and payload length in bytes. Use receive timeout for RX and queue timeout and transmit period for TX. Retain rolling counter and CRC controls, enabling dependent fields through their respective switches. Use zero-based byte positions.
- In each signal, distinguish the frame ID from the ECU parameter ID. Preserve byte order, signedness and numeric representation, zero-based start bit, bit length, gain, offset and optional invalid raw code. Keep fine precision for gain and offset. Enable the invalid code only when selected. For TX, expose the source override and gate the source selector on it.
- Validate active settings together. A message and its signals must use the same frame ID and match the route. Check the signal against the payload using the selected byte order. Active signal lengths are 1–32 bits. Allow zero in stored unused entries where the controller does. Classic CAN permits up to eight bytes. Larger CAN FD payloads use 12, 16, 20, 24, 32, 48 or 64 bytes. A numeric input range alone cannot enforce these combinations.

#### Keep the identifier domains separate

Use unsigned decimal controls with unit scale, zero translation and no decimal places for identifiers. Distinguish Classic CAN versus CAN FD from standard versus extended addressing. Check each field against the controller's representation.

| Destination | Value to store |
| --- | --- |
| CAN acceptance filter | Raw identifier or mask. Select ID type separately. Keep bit 31 clear. |
| CAN message, signal or router frame ID | Standard ID in the range 0–2047. For an extended ID, add 2147483648 to the raw 29-bit value. The largest encoded value is 2684354559. |
| CAN signal parameter or OBD2 parameter binding | Packed 32-bit ECU parameter ID from a FINAL slot comment. Use the supported entity range for the editable limit. For entities 0–4 the upper bound is 1342177279. Verify membership separately. |
| OBD2 PID | Service-specific two-digit hexadecimal PID in the caption. Keep this number separate from the parameter bindings. |

Trace a binding from the quoted data log label to its OutputChannel identifier and then to the preceding FINAL slot comment. For example, `Sensors / CKP / RPM` resolves to `rpm`. Convert the published hexadecimal ID to decimal for the binding. Slot numbers, byte offsets and effective IO aliases have no place in this field. Read and Write identify component parameter lists independently of CAN RX and TX. Keep the packed ID independent of source selection.

Maintain the [CAN and OBD2 reference](AutoECUv2_CAN_OBD2_Parameter_IDs.html) using its [maintenance guide](AutoECUv2_CAN_OBD2_Parameter_IDs.md). On a release, synchronize the runtime tag and INI revision. Rebuild the catalogue from FINAL comments and log entries and check the decoder, builder and worked examples. Keep the reference usable offline.

#### Routing, diagnostics and transports

For each CAN signal route, expose the inclusive ID interval, frame format, bus and signal service. Keep diagnostic routes separate from signal routes. Bind each ISO-TP route to its bus, physical and functional RX IDs, response TX ID and service instances. Preserve distinct DoIP and KWP routes even when their storage order differs from the menu.

In Diagnostics, group each ISO-TP instance's frame format, timeout, flow control and separation settings together. Keep UDS and KWP service switches together and provide OBD2 service and Mode 01 switches per instance. In DoIP, separate addressing and connection limits from EID and GID bytes and timing controls. Preserve byte order and expose one field per identity byte.

Build the Mode 01 groups for every OBD2 instance in ascending PID order, using blocks of 32 PIDs with inclusive hexadecimal ranges starting at 00. Include unsupported entries in the allocated range. Give each PID its Supported switch, Source selector and all six parameter positions in order. Enable the decimal ID fields when the source is ECU parameters. Preserve bindings while Built-in is selected. Zero means an unused binding. Check the PID handler for the number and meaning of inputs.

Under Transports, separate LwIP and PPP settings from local and peer IPv4 octets. Gate echo timing and missed echoes on LCP echo. Keep USB, VCP, WinUSB, RS-422 and baud settings distinct from PPP transport choices. Provide a TunerStudio dialog with service enablement, TCP, direct RS-422, direct USB VCP and TCP port. Preserve the factory port ownership policy. Direct RS-422 reserves the port otherwise available to PPP. Keep this mutually exclusive use distinct from the single active TunerStudio session.

## 5. Map live data

Use the runtime image returned by the controller. Its layout can differ from internal memory. Keep the following three signal meanings distinct.

| Signal | Meaning |
|---|---|
| Physical channel | A particular sensor, device, module or timing instance |
| IO channel | The physical signal currently assigned to an engine role |
| Calculated parameter | The value produced by the engine calculations after source selection and processing |

### Name channels and choose units

Look up the same signal in the approved INI first. Preserve its spelling, including acronym case. Keep the internal name, gauge caption and log label independent. A caption edit must leave references to the internal name intact.

For a new channel, follow the nearest equivalent declaration in the same family. Use a one-based instance in public names. Preserve special aliases already in use. Qualify a write channel with `Cmd` where its family distinguishes commands that way. Check uniqueness across all channel families.

| Family | Example | What the name identifies |
|---|---|---|
| Physical | `rtVvt2DutycycleTarget` | A numbered module and its target |
| Assigned IO | `ioBankedBank1MAPManifoldPressure` | A bank, role and measurement position |
| Calculated | `rtBank1MapPressure` | A processed bank value |

Determine units from the transmitted quantity and its scale. Match the equivalent signal in another instance before introducing a new spelling. Keep genuinely unitless values and unspecified raw inputs blank. Do not infer units from a word in an identifier. A duty fraction and a percentage require different scales. Use `C` for Celsius in runtime scalars and `°C` in calibration controls and gauge captions. Apply a conversion only once.

### Establish channel order

1. Start with the unsigned 32-bit millisecond counter. Expose ECU time in seconds using a scale of 0.001.
2. Enumerate FINAL channels in the controller's published order. Traverse devices, sensors, modules, timings and calculated parameters. Within each type, visit all supported instances. List read parameters before write parameters for each instance. Preserve parameter order and skip empty ranges.
3. Include the full supported capacity regardless of connected hardware or active cylinder count. Write channels report command values. Reading them must never issue actuator commands.
4. Start each FINAL type block with an uppercase family and type comment separated by ` / `. Immediately above each scalar, write a comment in the form `slot 15  id 0x18000000  valid001 bit 7`. Use the actual zero-based slot, eight uppercase hex digits after `0x`, the three-digit FINAL validity byte index and the bit within it. Check the packed ID against the controller layout independently of the slot. Keep channel names stable when offsets change.
5. Enumerate IO channels separately in the published role order. Within each role, traverse scope, slot, read parameters and write parameters. Use one scope for global roles. For a banked role, emit Bank 1 and Bank 2 in order before moving to the next role. Skip the separate Common scope. Keep global roles in their published positions, even when a global role follows a banked role.
6. Bind gauges and indicators that represent engine roles to the effective IO channels. Do not hard-code factory input assignments. An active bank uses the Common assignment when present and otherwise uses its local assignment. The controller resolves this priority. Do not add a separate Common value, mask bit, dashboard entry or log column. An inactive bank or unassigned role returns zero with validity cleared.

### Calculate offsets and validity

Use independent zero-based indices for FINAL and IO. Each floating-point value occupies four bytes. A mask byte represents eight consecutive values, with the first value in the least significant bit.

| Region | Placement |
|---|---|
| ECU time | First four bytes |
| FINAL values | Immediately after ECU time |
| FINAL validity | Immediately after the last FINAL value. Round the FINAL count divided by eight up to a whole byte. |
| Reserved region | Preserve the protocol's reserved byte between FINAL validity and IO values. |
| IO values | Immediately after the reserved region |
| IO validity | Immediately after the last IO value. Round the IO count divided by eight up to a whole byte. |
| Storage and revisions | Append the packed control status after IO validity. Preserve the common revision word even when no common binding is assigned. |

For a value, multiply its slot index by four and add the start of its value region. For validity, divide the slot index by eight. Add the integer quotient to the start of the corresponding mask region and use the remainder as the bit number.

Set `ochBlockSize` to the first byte offset after the status and revision block. Keep three-digit numbering for FINAL masks and two-digit numbering for IO masks. Test the validity bit independently of the value. A valid measurement may be zero.

Keep the runtime layout comment synchronized with the actual boundaries. Check that the last validity byte includes the final slot and clears any unused bits. Divide the total block length by the payload limit, rounding up, to determine the number of requests for a full read. Dashboard-only reads may use smaller ranges.

After inserting, removing or moving a channel, recalculate every affected offset, mask, named bit and indicator expression. Recheck gauge assignments, axis tracking and log entries against the intended signal names.

## 6. Organize the Compact dashboard

### Gauge menu

Limit the gauge menu to global IO, effective bank IO, global parameters, bank parameters and cylinder parameters. Keep physical channels, general digital inputs and outputs, time counters and mask bytes available for logging. Exclude them from the gauge menu.

Use flat categories with short names. Sort category names alphabetically and preserve template order within each category. Keep each category small enough to fit on a Full HD display. Split a large category by function or by consecutive instance ranges. Keep corresponding bank categories symmetrical.

Classify a signal by the function it serves. For example, the Bank 1 idle target belongs under Idle even when the controlled quantity is ignition advance. Match the corresponding channel in the other bank before relying on a word in the caption.

### Choose a gauge scale

1. Reuse the existing template by source identity. Keep its identifier, even when the numeric suffix differs from the new slot. Preserve both `aeRole` and `aeIOSlot` naming where they already exist.
2. For a new instance, copy the equivalent template in the same family. Change its identifier, source and instance caption together. Keep the category, units, range and precision consistent with its peers.
3. For a new quantity, select a range that covers its documented operating limits and preserves the sign. Use integer precision for flags and enumerated states. Use the measurement resolution and the convention of related gauges for continuous values. Verify that the value and displayed unit agree at both ends of the range.
4. Where no warning is intended, place both low thresholds one unit below the minimum and both high thresholds one unit above the maximum. Use the same precision for the gauge and its numeric readout. Preserve intentional warnings.

For example, the Bank 1 MAP role and the calculated MAP gauge both span 0–4 bar with two decimals. Verify each source independently even when its display settings match.

### Default instruments

Keep the front-page positions in row order. Preserve each position's gauge identifier and resolve its source through `[GaugeConfigurations]`.

| Row | Left | Center left | Center right | Right |
|---|---|---|---|---|
| Top | RPM | MAP | Throttle | Lambda |
| Bottom | Coolant | Intake temp | Advance | Knock retard |

Use the effective IO source for crankshaft speed and Bank 1 lambda. Use calculated values for the remaining positions. Preserve the original global or bank scope for each.

Use the global knock retard value supplied by the controller. It represents the largest nonnegative correction among valid configured cylinders. Treat it as invalid when no cylinder supplies a valid correction.

### Indicators

Keep four default indicators in this order — Bank 1 MAP validity, Bank 1 TPS validity, engine idle and engine running. Read MAP and TPS validity from the effective Bank 1 IO measurements. Use the global idle and runup flags for the engine states.

For a validity indicator, find the exact measurement in `[OutputChannels]`. Verify the source family, then derive the mask byte and bit from its slot. In the current layout, Bank 1 manifold pressure occupies IO slot 75. Integer division by eight gives byte 9 and remainder 3, so the test uses `ioValid09` and mask 8. A measured pressure of zero can still be valid.

For a trust indicator, read the corresponding trust channel. For a combined condition, require every stated condition. The Bank 1 IAT Valid & Trusted template combines calculated validity with the calculated trust flag. Preserve such bank-specific exceptions. Avoid duplicating the four defaults among optional templates.

Keep the existing Bank 2 MAP and TPS validity templates tied to the calculated bank parameters. Treat any change between IO and calculated validity as a change in signal meaning. Keep measurement validity, sensor trust and synchronization distinct.

Add an optional template only for a state or diagnostic condition that has a clear on/off interpretation. Place engine states first, followed by global IO, banks in numerical order, inputs and outputs. Sort by active caption within each scope. Include the scope in both captions. Choose the alert color according to which state indicates a fault. A false permission or inactive command alone does not imply a fault.

| Signal | False state | True state |
|---|---|---|
| Trust, validity, synchronization | Red background and white text. Use NOT Trusted, Invalid or NOT In Sync. | Green background and black text |
| Stepper failure and fan emergency command | Black background and white text | Red background and white text |
| Ordinary engine states, commands and permissions | Black background and white text | Green background and black text |

Use Disabled, Inactive, Stopped and NOT Allowed where appropriate. For digital inputs, test the input value for a nonzero state. For outputs, use the active state. Display the IN or OUT prefix, a spaced hyphen and the two-digit channel number. Keep the same caption in both states and indicate activity by color alone.

## 7. Maintain log columns

Include host time and every measurement and validity scalar in `[OutputChannels]` exactly once. Exclude bit aliases and display expressions, storage status and page revisions. A restricted gauge menu must leave the full set of log channels available. Count one column each for host time and ECU time, then add all FINAL and IO values and the separately rounded mask byte counts.

### Place a new column

Keep the existing columns in their original relative order. Use the full path in the preceding comment to locate the correct block. Insert a new quantity beside its related measurements, using the same order as the parallel instance. Keep related states of each numbered input or output together. For a new instance, copy the structure of the preceding instance and update its source names and labels together.

Start with host time. Order physical channels by device, module, sensor and timing. Follow them with assigned IO and its masks, then ECU time and FINAL masks. Place calculated values in global, bank and cylinder order. Finish with general inputs followed by outputs. Group banked IO by bank for logging, even though the wire layout groups it by role. Never sort the entire log by offset or label.

### Write a readable label

Preserve the spelling of existing labels so saved graph selections remain usable. For a new label, separate levels with one space on either side of a slash. Keep the physical family or compact scope prefix, the instance and the distinguishing quantity. Omit redundant parent paths. Use one-based instances and two digits for general inputs and outputs.

| Family | Sample label | Distinction to retain |
|---|---|---|
| Device | `Device / Stepper / Pos` | Physical device position |
| Module | `Modules / VVT2 / Duty Target` | Numbered module and target |
| Sensor | `Sensors / CKP / RPM` | Physical sensor |
| Timing | `Ign G1 / CY1 Advance` | Timing group and cylinder |
| Global IO | `IOGL / CKP / RPM` | Assigned role |
| Bank IO | `IOB1 / TPS / Pos` | Effective bank assignment |
| Global parameter | `PGL / Knock Retard` | Engine-wide calculation |
| Bank parameter | `PB1 / Idle Target RPM` | Bank calculation |
| Cylinder parameter | `PC1 / Knock Retard` | Individual cylinder |
| Digital IO | `Output 01 / Active` | Number and observed state |
| Validity | `IO Valid 000-007` | Source family and inclusive slot range |

Shorten a label only when necessary for readability. First remove repeated component names, then use the abbreviations of the same family. Prefer `Pos` for position and `Cmd` for a command. Retain full words such as Target when they fit. Keep raw, filtered, target and commanded values distinguishable. Compare neighboring entries in Quick Views at the intended display scale. A fixed character count cannot predict the width of a proportional font.

Require case-insensitive uniqueness across the full log. If two labels collide, restore the missing scope, instance or signal qualifier. For mask labels, pad IO endpoints to three digits and leave FINAL endpoints unpadded. Stop the final range at the last actual slot.

### Select numeric precision

| Quantity | Log format |
|---|---|
| Host time and ECU seconds | Three decimal places |
| Global knock retard | Two decimal places |
| Other floating-point runtime values | Six decimal places |
| Validity masks | Decimal integers |

Keep logging precision independent of gauge precision. A dashboard-only change must leave the entire Datalog section byte-for-byte unchanged.

## 8. Verify the result

Review the differences in two passes. First compare the meaning of each item and its references. Then compare the actual text. Matching counts alone cannot detect swapped fields.

| Check | Match by | Investigate |
|---|---|---|
| Parameter controls | Group, quantity and instance, then page address, offset and storage type | An old identifier now edits a different field, or an extra field appeared without a requested change |
| Runtime | Source family, scope, instance, direction and quantity | Different units, scale, slot or mask without a matching interface change |
| Editors | Table identity, axis and source instance | A global channel replaces a bank value or the two editors track different signals |
| Dashboard | Referenced signal and template identity | Unexplained changes in range, precision, category, color or alert polarity |
| Log | Source signal, then label, format and relative order | Missing or duplicate columns, renamed headers or unintended reordering |

### Check the calibration editors

- Read a slice of the index page starting at a nonzero offset and verify its first and last bytes. Confirm that saving a tune excludes the index arrays and editing Y leaves X read-only.
- Test 16 points at 0.4 V per step. The first two values must be 0 and 0.4 V and the last must be 6 V. With 256 points at 5/256 V, check 2.5 V at index 128 and 4.98046875 V before display rounding at index 255. Check the index fallback, then restore the step. Repeat with a 32-point sensor and verify that another instance remains unchanged.
- Change a reference point, switch modes and read back both tables. Check minimum, maximum and unused counts. If values collapse to zero, show a large negative sentinel or trigger a page-size error, check raw index bytes, page ownership, count references, scale and capacity before changing plot ranges.
- With a reduced lag width, edit the first cell of the second row. Verify element 16 and confirm that the inactive tail of row one is unchanged. Restore the original values and dimensions.

### Check topology and communication

- Compare the page registry with the generated read, write and burn entries. Check the first and last entry of every repeated group against the target layout and factory image. Check bounds and bit overlaps, including packed selectors and fields separated by padding.
- Exercise the configured count limits offline and on a controller. Change four cylinders to eight and back. Check cylinder assignments, Injector 5–8, per-cylinder ignition controls, output pins and trims. Change two banks to one and back. Check the complete Bank 2 IO folder, FPS and FTS shortcuts and trims. Confirm that the physical components, OBD2 PID list, gauges and log channels remain available. Reread flags before testing trim writes.
- Check that both paths to each fuel assignment refer to the same constant. Change air priorities and verify that the VE and IAT table identities stay fixed. Check both directions of a power transition independently.
- For CAN, compare a standard ID and an extended ID across a filter, message, signal and route. Verify that only the encoded frame ID receives bit 31. Check the first and last item of every numbered menu range. Verify dependent controls for CAN FD, counter, CRC, invalid raw value and source override.
- For diagnostics, follow one physical RX request through the router and ISO-TP service to its configured destination and TX response ID. Switch an OBD2 PID between Built-in and ECU parameters and check all input positions. Compare a binding with the HTML decoder. Check IPv4 octet order, DoIP identities, time scales and serial ownership separately.
- Confirm that every menu target resolves to one dialog, curve or grid. Verify that the combined module and device groups and injector lag editors contain no duplicate entries. Inspect the longest labels and numeric values in TunerStudio.

### Acceptance checks

1. **Structure.** Check that all page lists agree, identifiers are unique and references resolve. Verify menu targets, dialog fields, axis channels, gauge templates, indicator expressions and log entries.
2. **Calibration.** Confirm that each scalar and array fits its page and that writes respect active dimensions and access restrictions. Check that inactive banks and cylinders hide the correct controls.
3. **Runtime.** Compare the complete ordered channel list with the controller's published layout. Verify the first and last values in each region, mask boundaries, the reserved byte and the last readable byte. Check fragmented requests and reads that start partway through a floating-point value.
4. **IO assignments.** Verify shared assignment priority, independent bank assignments, reassignment to another physical input, an unassigned role and an inactive bank. Check the value and validity bit together.
5. **Editing.** On a test controller, record the original values, edit one active table cell and one writable parameter, read both back and restore them. Verify that adjacent bytes remain unchanged. Check VE MAP and a second table for flicker while idle and during edits.
6. **Dashboard.** Verify the default gauge order, units, indicator labels and colors on a freshly loaded default panel. A saved panel may retain the colors associated with an earlier indicator position. Preserve the user's saved panel during the check.
7. **Logging.** Record a new short log and compare its column headers with Datalog. Existing logs retain their original headers. Inspect the longest adjacent labels in Quick Views and confirm that their differences are visible. Confirm that channels excluded from the gauge menu remain available in the log.
8. **Comparison.** Compare the finished INI directly with the approved copy. For a no-change check, save a copy and compare it byte for byte against the original working copy with the same checkout settings. For a changed configuration, account for each difference. Remove unrelated formatting changes, renaming and reordering. Record which checks were completed and which still require a controller.
