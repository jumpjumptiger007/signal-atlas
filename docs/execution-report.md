# Radio Explorer v0.1 Execution Report

Updated: 2026-10-05

This is the canonical evidence log for Gates 0–6. Hardware checks remain separate from simulator and host validation.

## Gate summary

| Gate | Status | Evidence |
| --- | --- | --- |
| 0 — Baseline verification and plan intake | PASS | Pinned bootstrap and baseline inputs verified below. |
| 1 — Domain core and registry pipeline | PASS | Corrective iteration 2 was independently reviewed and marked DONE; updated sanitizer/static evidence and footprint are recorded below. |
| 2 — Mock backend and final UI | PASS | Pinned Simulator boot and complete runtime matrix observed, including normal/empty/failure/overflow, button navigation, Mini Radar pause, and stable selected-list order. Simulator BLE is mock-only. |
| 3 — Wi-Fi backend | PASS | Donor lifecycle, host mapping/failure/restart tests, production build, and Simulator-emulated AP discovery through the common Nearby UI pipeline verified. |
| 4 — NimBLE passive observer backend | PASS | Observer-only v5.5.3 production build and merged Full Flash verify; passive bounded GAP pipeline host tests PASS; no hardware/RF claim. |
| 5 — Scheduler, persistence, and stress | PASS (non-hardware contract) | Official pinned-Simulator execution captured runtime memory and production NVS history commit/reboot/restore/session advancement/known-identity behavior; host stress, history, scheduler, and clear-state tests pass. Clear-history persistence across a second Simulator reboot was not exercised. BLE RF and NimBLE-host stack remain hardware-only. |
| 6 — Release builds and artifacts | PASS (non-hardware contract) | Production and Simulator Full Flash artifacts are verified; static, firmware, full validation, and diff checks pass. Physical-device acceptance remains separate. |

## Gate 0 — Baseline verification and plan intake

- Bootstrap required: YES
- Bootstrap result: PASS
- Branch: `feature/radio-explorer`
- HEAD: `33d3d1d93a1125b356b47b6d83a7a60121be801e`
- Expected baseline: `33d3d1d93a1125b356b47b6d83a7a60121be801e`
- Remote: `upstream` → `https://github.com/FoloToy/ai-passport.git`
- `git status --short --branch` after bootstrap and report creation:

  ```text
  ## feature/radio-explorer
   M AGENTS.md
  ?? .DS_Store
  ?? README.md
  ?? docs/codex-autopilot-goal.md
  ?? docs/donor-audit.md
  ?? docs/execution-report.md
  ?? docs/gates.md
  ?? docs/hardware-acceptance.md
  ?? docs/implementation-spec.md
  ```

- No unrelated meaningful user content was overwritten; no protected-content collision was encountered. `.DS_Store` was preserved in place.
- No commit created.
- Canonical planning files present and byte-compared to the saved copies: PASS (7/7).
- `.DS_Store`: preserved in place; treated as benign metadata under the updated `AGENTS.md` rule.
- Plan intake: PASS. Required Radio Explorer documents and upstream `docs/development/ai-guide.md` were read.
- Required skills: PASS — `passport-develop`, `passport-setup`, `passport-build`, `passport-device-test`, and `passport-debug` are available in the installed skill catalog.
- Donor map compatibility: PASS. Each frozen revision below was fetched and its resolved `FETCH_HEAD` matched the pinned SHA. The specified ESP-IDF, reelyActive, and Nordic source paths exist at those commits.

| Donor | Pinned revision | Gate 0 verification |
| --- | --- | --- |
| FoloToy AI Passport | `33d3d1d93a1125b356b47b6d83a7a60121be801e` | Workspace baseline; lifecycle/BSP/config files present. |
| ESP-IDF | `2c211b236707889e8400c4dc5644dd5c4ee071e0` | Passive BLE example path present. |
| ESP32-BLECollector | `18929248287322d62b738d3ff0837313b71fd400` | Exact reference-only revision available. |
| reelyActive advlib-ble | `b23768dab5a3e59f941f2ab44a10a7c51c49abbb` | Exact generic parser reference revision available. |
| reelyActive manufacturers | `952b448e12c2a60ea2cf9a4e22b4dd10e5540112` | iBeacon decoder and test-vector paths present. |
| reelyActive services | `1351ff0a63aa8e170cb0c9807423739641d9de6f` | Eddystone decoder and test-vector paths present. |
| Nordic Bluetooth Numbers DB | `d379cc06c9c3681bc1c1cd4d61c246a0b0f80b0e` | Company, Service UUID, and Appearance JSON paths present. |
| AI Passport Simulator | `91b0914e5400df4d2bbb102774970c509ef39151` | Exact validation-environment revision available. |

Baseline compatibility observations:

- The pinned baseline contains the specified ESP32-C3 Passport BSP and matching 240 × 320 ST7789P3 / three-button definitions.
- `main/demo_radio.c`, `main/demo_wifi.c`, and `main/demo_ble.c` provide the required NVS/network preparation, Wi-Fi lifecycle, and owned NimBLE host-task stop patterns.
- NimBLE observer is disabled in the baseline defaults; enabling the minimal observer role is an expected production-profile change.
- The baseline partition table has a 24 KiB NVS partition and a single factory app. The planned history capacity may require a measured, documented partition adjustment within 8 MiB.
- No blocking mismatch found. No firmware build is required for Gate 0.
- Deviations: None.
- Temporary planning-file backup: `/private/tmp/radio-explorer-bootstrap.eAd7A5`.

## Cross-gate verification summary

| Check | Status | Evidence |
| --- | --- | --- |
| Build | PASS | Latest `./tools/validate.sh --firmware` and complete `./tools/validate.sh` pass. Production Full Flash is 2,920,608 bytes; current normal Simulator Full Flash is 2,774,720 bytes. |
| Host tests | PASS | Latest `./tools/validate.sh --static` and the static phase of complete `./tools/validate.sh` pass, including Wi-Fi/BLE lifecycle/normalization, scheduler, 512-entry codec/state, and 50-cycle scheduler/history stress tests. |
| Simulator tests | PASS for applicable non-hardware checks | Gate 2 matrix/suite (72/72), Wi-Fi path, official-worker UI/runtime capture, UART memory sampling, and production NVS history reboot/restore were exercised on the pinned Simulator. Clear-history persistence across a second reboot and real BLE Controller/RF remain unverified. |
| Device tests | NOT RUN | — |
| BLE RF/HARDWARE | UNVERIFIED — REAL DEVICE REQUIRED | Physical-device acceptance has not been run. |

## Release and hardware risks

- IEEE MA-L / MA-M / MA-S transformed-dataset redistribution requires public/commercial release review; no clearance is claimed.
- All physical-device checks in `docs/hardware-acceptance.md` remain unverified.

## Gate 1 — Domain core and registry pipeline

- Status: PASS — C2C independently reviewed corrective iteration 2 and returned DONE.
- Implemented normalized bounded Wi-Fi/BLE observations and exact identity semantics (Wi-Fi BSSID; BLE address plus address type), local/multicast address suppression for IEEE lookup, fixed-capacity dedupe/update store, counters, monotonic wrap-safe staleness/expiry, bounded eviction, selected-item protection, and stable row order freeze/resume.
- Implemented bounded BLE AD parsing for names, TX power, Company ID, Appearance, 16/32/128-bit Service UUID lists, and bounded manufacturer/service-data previews (24 bytes each). Duplicate single-value fields are first-wins; a complete local name replaces a shortened name. UUID overflow is explicitly flagged. A later Eddystone Service Data field takes precedence over earlier unrelated Service Data; on-air 16-bit UUID bytes remain little-endian (`AA FE` for FEAA).
- Implemented the frozen iBeacon and Eddystone UID/URL/unsecured-TLM subset with bounded output. The UID decoder now follows the donor's single ranging/TX byte followed directly by namespace and instance, and accepts only donor-defined 18-byte truncated or 20-byte full frame layouts. URL TX power comes from its first payload byte. TLM uptime is preserved in its raw 100 ms unit. EID, encrypted TLM, Find Hub, and unrelated Apple frame classification remain out of scope.
- Registry pipeline: deterministic offline generator and flash-resident sorted tables; IEEE prefix lookup checks MA-S 36-bit, MA-M 28-bit, then MA-L 24-bit; Bluetooth Company ID, standard/custom Service UUID, and GAP Appearance lookups are provided. Runtime does not load source JSON/CSV.
- Registry build ID: `4864e84a7e15`.
- Source revisions and hashes: see `main/identify/registry_metadata.json`; Nordic input revision `d379cc06c9c3681bc1c1cd4d61c246a0b0f80b0e`. IEEE MA-L/MA-M/MA-S CSVs were retrieved 2026-10-05; exact hashes are recorded in metadata.
- Generated row counts: MA-L 40,298; MA-M 6,619; MA-S 7,214; Company ID 4,022; Service UUID 129; Appearance 302.
- Two conflicting MA-L assignments (`0001C8` and `080030`) were excluded from deterministic lookup rather than shown as factual organization names. Both conflicting candidate sets remain recorded in generated metadata. This is the narrow, conservative response to concrete ambiguity in the official source listing; all other valid MA-L/MA-M/MA-S prefixes remain represented.
- Generated C source size: 8,673,860 bytes (`registry_data.c`); logical static lookup tables plus string pool: 1,319,367 bytes (1.258 MiB); string pool: 808,117 bytes; unique names: 34,774. Generator metadata is 1,748 bytes.
- Nearby memory after full protocol snapshots: `sizeof(nearby_record_t)` = 164 bytes; capacity = 96; total static store = 15,768 bytes (616 bytes below the 16 KiB target). The identity's kind storage was narrowed to one byte without changing Wi-Fi/BLE identity semantics.
- Focused C suite: PASS under AddressSanitizer + UndefinedBehaviorSanitizer. The older captured diagnostic (`nearby_record_t` = 168 bytes; 96-record store = 16,152 bytes) predates the current one-byte identity-kind representation and is superseded. Current sizing is `nearby_record_t` = 164 bytes and a 96-record store = 15,768 bytes. The suite covers exact donor UID offsets and both supported lengths, URL TX power, TLM 100 ms units, complete parser→iBeacon/UID/TLM decoding, Eddystone after unrelated Service Data, malformed/truncated AD and frame boundaries, plus identity/store/registry cases.
- Store-specific regression coverage: PASS — overflow evicts an eligible stale record ahead of a fresh candidate while protecting the selected item; an observation for a new identity after freeze timeout resumes sorting and preserves selected identity.
- Registry-generator tests: PASS, 4 tests. Identical generated C/header/metadata compared byte-for-byte; synthetic overlapping IEEE assignments exercised 36 > 28 > 24 precedence; ambiguous prefixes are explicitly excluded; malformed UUID input fails closed.
- Reproducibility: PASS. Regeneration from the checked-in six input files produced byte-identical `registry_data.c`, `registry_data.h`, and `registry_metadata.json`.
- Static validation: PASS — latest `./tools/validate.sh --static` (full host suite, repository checks, Actionlint, corrected Radio Explorer tests). On macOS, the validation script selects the platform-native linker dead-strip flag for upstream demo host tests; Linux retains `--gc-sections`.
- Donor provenance/notices: PASS — implementation details appended without changing frozen donor decisions in `docs/donor-audit.md`; required reelyActive MIT and Nordic BSD-3-Clause notices and IEEE attribution/legal caveat are in `THIRD_PARTY_NOTICES.md`.
- Build: NOT RUN in Gate 1. Simulator: NOT RUN in Gate 1. Device tests: NOT RUN. BLE RF status remains `UNVERIFIED — REAL DEVICE REQUIRED`.
- Known issues/deviations: two conflicting IEEE MA-L prefixes are deliberately unassigned in the generated table; IEEE transformed-data redistribution review remains unresolved. The first C2C review correctly rejected Gate 1 due to UID offsets, preview capacities, URL TX field, and two store/parser paths; these were corrected, retested, and independently verified in iteration 2. No blocking host/static failures remain.

## Gate 2 — Mock backend and final UI

- Status: PASS — implementation, host/static checks, pinned Simulator build, boot, and required runtime matrix PASS. BLE RF/HARDWARE is still `UNVERIFIED — REAL DEVICE REQUIRED`.
- Replaced the product startup path in `main/main.c`; the upstream demo pages remain available as donor source but are no longer compiled into or launched by the Radio Explorer application. Product startup initializes only display/LVGL, buttons, optional battery reading, and the Radio Explorer app; audio/I2S and BLE controller startup are absent.
- Added a pure-C app state layer for Nearby/Detail/History, one-level modal return, ALL/WI-FI/BLE mode selection, pause, backend/error/empty state, bounded volatile History summaries, selection, overflow presentation, and the Nearby-only-while-scanning radar predicate.
- Added a platform-neutral backend contract, bounded raw-AD observation builder, and explicit Simulator-only `MockBleScanner`. Deterministic fixtures cover named/unnamed BLE, RSSI updates for repeated identities, Company ID/iBeacon, Service UUID/Appearance, and Eddystone UID/URL/TLM; empty/failure/overflow scenarios are host-testable. Observations pass through the existing AD parser and protocol decoders before entering the same Nearby store as the product app.
- Added original Instrument Green Nearby, shared scrollable Detail, History, reusable Quick Menu/Filter/Clear History/About modal, and a local 24×24 Mini Radar. The six fixed Nearby rows now use a host-testable mode-filtered window around the selection; mode changes rehome an invisible selection and OK cannot open a filtered-out record. History UI, selection, detail, and window use one deterministic recency order, with its six-row window following the selected item. History is volatile for Gate 2 only. Clear History defaults to Cancel and leaves Nearby intact. Nearby `NEW` status compares against the boot-history identity snapshot; no dates are fabricated. Synthetic history seeding is restricted to an explicit simulator-only configuration.
- Controls: UP/DOWN navigate lists, Detail scroll and modal options; OK click opens/selects/confirms; Long OK opens Quick Menu on Nearby and backs/closes elsewhere. Radar timer is 143 ms and radar is inactive unless Nearby is scanning.
- Simulator profile: `CONFIG_RADIO_EXPLORER_SIMULATOR` is explicit, compiles the mock backend only, and simulator defaults disable Bluetooth. Kconfig exposes Normal/Empty/Failure/Overflow mock scenarios without adding a production UI feature. `tools/validate-simulator.sh` enforces ESP-IDF 5.5.3, verifies the profile is Bluetooth-off, produces/verifies a merged Full Flash image, and stores it separately under `build/radio-explorer-simulator/`. Structural regression tests assert the product shell no longer references `ui_pixel`, demo registration, or NimBLE startup.
- Detail evidence formatting is now pure-C and host-testable: OBSERVED includes raw Appearance value; RESOLVED includes appearance names, registry results, and decoded iBeacon/Eddystone frames; POSSIBLE is omitted when no inference exists; SEEN precedes RAW; unresolved raw-only bytes do not create an empty RESOLVED section. Company ID remains explicitly described as the advertising data owner.
- Host/static: PASS — `./tools/validate.sh --static`; app-state tests cover screen/modal transitions, bounded selection windows, filtered navigation and inaccessible filtered records, eight-item recency-sorted History navigation/window, clear/cancel, RSSI/dedupe, selection freeze, radar gating, empty/failure/overflow; MockBleScanner tests cover raw AD parsing and iBeacon/Eddystone decoding; detail formatter tests cover evidence ordering/classification and history fallback. `git diff --check`: PASS.
- Environment: ESP-IDF checkout `/Users/yiqiangliu/Developer/esp/esp-idf-v5.5.3`, tag `v5.5.3`, commit `2c211b236707889e8400c4dc5644dd5c4ee071e0`; Python `/Users/yiqiangliu/.espressif/python_env/idf5.5_py3.10_env` (3.10.6); compiler `riscv32-esp-elf 14.2.0_20251107`; esptool 4.12.0; managed dependencies button 4.2.0, cmake_utilities 1.1.1, esp_codec_dev 1.6.2, esp_lvgl_port 2.9.0, LVGL 9.5.0. The sandbox-only psutil fallback at `/private/tmp/radio-explorer-idf-sandbox/sitecustomize.py` is injected only for validation; existing `/Users/yiqiangliu/.espressif/v6.1` was not changed. Simulator checkout `/private/tmp/radio-explorer-passport-simulator`, exact commit `91b0914e5400df4d2bbb102774970c509ef39151`; runtime Node 22.18.0/npm 10.9.3. Simulator server was local-only at `127.0.0.1:4190`.
- Simulator Full Flash build: PASS. Current normal image `build/radio-explorer-simulator/FoloToy-AI-Passport-full.bin` is 2,765,920 bytes (app 2,569,312 bytes; factory partition 8,192,000 bytes at `0x30000`) and layout-verified. Updated app-level selected-list freeze uses 180 observation updates; after selecting a Nearby row, its order remained stable for a 3-second runtime observation while RSSI/seen values continued updating. Host freeze/resume tests also pass.
- Runtime matrix: PASS — Simulator booted the merged image under ESP-IDF v5.5.3; UP/DOWN/OK controls and Nearby → Detail → back worked; Nearby long-OK Quick Menu, Filter, History, History Detail reuse, Clear History confirmation/action, scanning Mini Radar and paused/frozen radar were exercised. Normal mock BLE records appeared. Separate Empty image displayed `NO OBSERVATIONS YET`; Failure image showed `BACKEND ERROR`/scanner error; Overflow image reached 96 records and displayed `CAPACITY FULL · OLDEST SUITABLE ENTRY ROLLS OFF`. BLE-off profile is verified by the build script (`CONFIG_BT_ENABLED` is not enabled), so Simulator did not initialize the real BLE Controller. Mock observations were confirmed to use the shared production normalizer/parser/model/detail path by implementation wiring and host tests. The Simulator suite passed 72/72 tests. These results validate only the Simulator/mock path, not BLE RF.
- Clear-history UI confirmation and in-session clearing were exercised; the continuously active mock scanner subsequently recorded fresh sightings again. This is expected and is not evidence of persistent-history reboot behavior (Gate 5).
- Gate 2 History remains volatile and is not reboot-persistent; persistent history is a Gate 5 item.
- BLE RF/HARDWARE remains **UNVERIFIED — REAL DEVICE REQUIRED**. Simulator/mock BLE is not hardware verification.
- Execution-policy correction (not a product deviation): canonical execution documentation is English-only unless the user explicitly requests a translation. The superseded `docs/execution-report.zh_CN.md` is not authoritative and is not maintained. Repository checks treat `AGENTS.md` and canonical execution records as English-only. The user pre-authorized non-destructive pinned toolchain/Simulator/dependency preparation; exact paths and versions are recorded above, and no environment blocker remains. No commit, push, release, or hardware flash was performed.

## Gate 3 — Wi-Fi backend

- Status: PASS — host mapping/fault-injection/lifecycle tests, production build, and Simulator-supported Wi-Fi discovery PASS. Physical Wi-Fi RF remains device-only and is not claimed here.
- Donor provenance is recorded in `docs/donor-audit.md`: direct FoloToy `demo_radio.c` NVS/network preparation; `demo_wifi.c` lifecycle patterns; bounded STA scan records are normalized into `RadioObservation` and the common event/Nearby pipeline.
- No association, credentials, monitor mode, or client sniffing is used. Scanner start failure unwinds registrations/netif/driver state; repeated lifecycle and failure-injection test coverage passes.
- Validation: `./tools/validate.sh --static` PASS; current Gate 6 production build compiles this backend. In Simulator WI-FI mode, the emulated `Emulator Host Bridged` AP was displayed through the shared Nearby pipeline. No association was attempted. This is Simulator behavior, not physical RF acceptance.

## Gate 4 — NimBLE passive observer backend

- Status: PASS for hardware-independent contract. BLE RF/HARDWARE remains `UNVERIFIED — REAL DEVICE REQUIRED`.
- Donor provenance is recorded in `docs/donor-audit.md`: FoloToy `demo_ble.c` lifecycle and the pinned ESP-IDF v5.5.3 `blecent` passive discovery/report path. GAP callbacks copy only bounded reports into an 8-entry/<=1 KiB queue; AD parsing and normalized events are processed later. Duplicate filtering is off; connection/GATT/security/bonding code is not invoked.
- Observer configuration: ESP32-C3 target, observer enabled, central/peripheral/broadcaster disabled, NimBLE security disabled, Simulator profile excludes `ble_scanner.c` and has Bluetooth disabled.
- Build: PASS using ESP-IDF v5.5.3 with Gate 5 history/partition changes. Current app image: 2,723,424 bytes; factory partition: 8,192,000 bytes at `0x30000`; remaining partition capacity: 5,468,576 bytes. Production Full Flash: `build/FoloToy-AI-Passport-full.bin` (2,920,032 bytes at offset `0x0`); `tools/verify_firmware.py` verified the bootloader, partition table, app bytes, partition-table MD5, offsets and bounds. Formal `./tools/validate.sh --firmware` also PASS, producing debug archive `build/firmware/3e8084c4a96c10ca0859b9013dea28382ebaaa366c637771edb10e54ccf7d5c5/`.
- Linker size report: Flash `.rodata` 1,524,788 bytes, `.text` 1,067,758 bytes; DRAM used 219,116 / 321,296 bytes with 102,180 bytes static-region remainder; BSS 88,648 bytes. This is link-time region evidence, not runtime free-heap or largest-block measurement.
- Host validation: `./tools/validate.sh --static` PASS, including BLE report queue, passive parameters, duplicate filtering, address type, bounded parser pipeline and stop acknowledgement tests. Simulator mock contract continues to use the production normalizer/model/parser path.
- Minimal IDF compatibility adjustment: disable `CONFIG_BT_NIMBLE_SECURITY_ENABLE` in `sdkconfig.defaults` so observer-only/static-to-dynamic NimBLE does not retain an unresolved `ble_sm_deinit` reference. This removes unneeded security features and does not enable connections.

## Gate 5 — Scheduler, persistence, and stress

- Status: PASS for the non-hardware Gate 5 contract. BLE RF/HARDWARE remains `UNVERIFIED — REAL DEVICE REQUIRED`.
- Centralized scheduler is implemented in `main/radio/scheduler.c`: ALL starts with a 5,000 ms BLE window then alternates with a 2,500 ms Wi-Fi window; explicit WI-FI, BLE and PAUSED modes are deterministic and wrap-safe. Scanner worker owns transitions; the UI owns no timing.
- Persistent history is implemented with 512 bounded records and an ESP-IDF NVS blob in namespace `radio_exp`, key `history`. Schema v1 stores identity, first/last persistent session, observation count, last RSSI and classification flags with CRC32. NVS session ID increments at boot. Updates are checkpointed at 60-second intervals; clear-history schedules an immediate commit of an empty encoded history blob. The app does not call a whole-partition NVS erase or erase unrelated keys. Corrupt/incompatible schemas fail closed, log, and do not trigger erase. Runtime history reboot persistence is demonstrated below. The Simulator reboot retained Wi-Fi PHY calibration state (first-boot fallback/save did not recur) and no NVS erase was logged; a dedicated unrelated-key sentinel was not used.
- NVS partition: 128 KiB at `0x9000`; PHY data at `0x29000`; factory app at `0x30000`, size `0x7D0000` (8 MiB total preserved). This matches the implementation-spec's initial ~128 KiB history/storage allowance.
- Host evidence: `./tools/validate.sh --static` PASS. Scheduler boundary/pause/wrap tests PASS. `tests/test_history_codec.c` round-trips all 512 records and checks schema, size and CRC corruption. App state restores session/new semantics and clears the fixed-capacity store. `tests/test_radio_stress.c` runs 50 mode/pause/observation/history-serialization cycles with fixed-capacity assertions; PASS.
- Complete history memory accounting: `radio_history_record_t` is 28 bytes × 512 = 14,336 bytes in `s_state.history`; `history_store.c` has a static `s_blob[RADIO_HISTORY_BLOB_BYTES]` of 11,288 bytes (24-byte header + 512 × 22-byte encoded records); `history_codec.c` uses a 512-entry `uint16_t order[]` scratch array of 1,024 bytes on the caller's stack during encoding. Thus the identified history record-plus-store static footprint is 25,624 bytes, plus 1,024 bytes transient encoder stack (26,648 bytes combined at encode time, excluding unrelated app state and the scanner task's remaining stack). The 8 KiB history working-RAM figure is an engineering guardrail, not an automatic failure threshold. The deviation is evaluated against the runtime measurements below, not link-time DRAM remainder.
- Runtime capture correction: the prior `tools/capture-simulator-uart.mjs` direct `run_batch` harness omitted official worker services and is retired; it is not evidence. The pinned Simulator at `/private/tmp/radio-explorer-passport-simulator` (commit `91b0914e5400df4d2bbb102774970c509ef39151`) was run through its official local browser/worker path at `http://127.0.0.1:4190/`, retaining `EmulatorNetworkBridge`, network drain, board servicing, frame flush, unsupported-feature detection, and restart behavior. The displayed Radio Explorer Nearby/Detail UI and advancing CPU counter proved the original image entered `app_main`; PC `0x40385b9e` was not a boot failure. The missing UART was a console-routing mismatch: the production defaults route to USB Serial/JTAG, which this Simulator UART panel does not capture. The Simulator-only defaults now route ESP-IDF output to UART0 (`CONFIG_ESP_CONSOLE_UART_DEFAULT=y`, USB Serial/JTAG disabled); production defaults are unchanged. `tools/validate-simulator.sh` asserts this capture configuration.
- Actual Simulator memory evidence from the UART-enabled normal Full Flash (`ESP-IDF v5.5.3`, Simulator revision above): startup `memory task=app_startup free=143572 min=143572 largest=114688 stack_free=2160` bytes at 327 ms; steady scanning `memory task=radio_scanner free=85012 min=38396 largest=73728 stack_free=1952` bytes at 30.146 s. After 36 Wi-Fi scan starts in the first run (UART time 270.492 s), readings remained stable. Continued official-worker execution across the official reboot logged 113 Wi-Fi scan starts by UART time 561.361 s; the latest repeated samples were `free=84860 min=38244 largest=73728 stack_free=1952` bytes in Detail while the scheduler continued cycling. Host `tests/test_radio_stress.c` independently passes its 50 mode/pause/observation/history cycles. This is mock/simulator evidence, not BLE Controller/RF testing. NimBLE-host high-water is unavailable in this Bluetooth-disabled Simulator profile and remains hardware-only. Steady free heap and largest block exceed the 48 KiB / 24 KiB desired targets; the transient minimum is 38,244 bytes (9,908 bytes below the desired 48 KiB). No monotonic decline or capacity failure occurred across >50 Simulator scan starts plus host stress; measured headroom does not justify representation/buffering optimization for this Gate, but the transient minimum and board-specific memory remain Hardware Acceptance risks.
- Production NVS reboot evidence: the first Simulator boot restored `count=0 stored_session=0 active_session=1 generation=0`, then committed `session=1 generation=1 count=1`. After mock observations and a 60-second checkpoint, the production history store committed `session=1 generation=2 count=6`; subsequent checkpoints reached generation 5 with count 6. The Simulator UI's official hard-restart control invoked the pinned worker's `emulator.restart()` without reloading the Full Flash. The next boot logged `history restore count=6 stored_session=1 active_session=2 generation=5`, followed by `history commit trigger=startup session=2 generation=6 count=6`. Nearby/Detail showed the restored identity as Seen, not NEW. Wi-Fi PHY calibration fallback/save appeared on the first boot only and did not recur after restart, consistent with unrelated Wi-Fi NVS data surviving; no NVS erase was logged. The 128 KiB NVS partition and production `radio_exp/history` path were used; this was not a host codec substitute.
- Clear-history persistence across a second restart was not exercised through the Simulator UI. The production clear path and host state/codec tests pass, but the available browser interaction exposed clicks rather than a held long-OK gesture needed to reach the confirmation flow. This remains an explicitly unrun Simulator sub-check; it is not represented as hardware evidence. No hardware flash was performed.
- Gate 5 evidence summary: 50 host stress cycles PASS; 113+ Simulator scan starts PASS; history serialization/state tests PASS; scheduler tests PASS; runtime heap, minimum heap, largest-block, and app/scanner stack values recorded above; production NVS create/checkpoint/reboot/restore/session-advance/known-identity evidence PASS (post-reboot checkpoints advanced through generation 15 with count 6). Real NimBLE-host stack and RF remain hardware-only. Gate 5: PASS for non-hardware contract.

## Gate 6 — Release builds and artifacts

- Status: PASS — all non-hardware Gate 6 deliverables and validations pass. Device tests remain unrun; no release/publish action was taken.
- Production: app image 2,724,000 bytes at `0x30000`; factory partition 8,192,000 bytes; remaining 5,468,000 bytes. Latest verified merged Full Flash: `build/FoloToy-AI-Passport-full.bin` (2,920,608 bytes; starts at `0x0`); SHA-256 `b5ac411f34994d615dfea504bf5e4fde9423a3b49b3592aaafdbcf27d2d63777`. Verified debug archive: `build/firmware/b5ac411f34994d615dfea504bf5e4fde9423a3b49b3592aaafdbcf27d2d63777/`; matching ELF SHA-256 `4e040208b0f390dbe0082d3faa77b614877916efcf45f2c8255bca049124ab93`.
- Current UART-enabled normal Simulator app image: 2,578,112 bytes; factory partition: 8,192,000 bytes at `0x30000`; remaining 5,613,888 bytes. Latest verified Simulator Full Flash: `build/radio-explorer-simulator/FoloToy-AI-Passport-full.bin` (2,774,720 bytes; starts at `0x0`; image/partition layout verified); SHA-256 `0cbe7e63edb3afd3c2a6adc3add996a14105a8bb7995490a16d69418f663a4da`.
- Scenario Full Flash images: Empty 2,765,920 bytes, SHA-256 `581e5a85d41b3987c8241d37e513fd29d81868ed4c12aed462946b0bca2649de`; Failure 2,765,920 bytes, SHA-256 `7c2288d2363a05a23f6a45ab4193d3dc5687a2013c44fc659d31176dd28e0b87`; Overflow 2,765,920 bytes, SHA-256 `e5897211a3f5e622fbcd9d6209ae68e51b428ec99a5c22ab5a6c71df62530f03`.
- Final validation after the official Simulator capture correction and Gate 5 evidence: `./tools/validate.sh --static`: PASS (repository/static checks and all host suites, including 50-cycle stress); `./tools/validate.sh --firmware`: PASS; complete `./tools/validate.sh`: PASS; normal Simulator build/layout/Full Flash verification: PASS (UART0 Simulator profile, image SHA above); `python3 tools/archive_firmware.py verify build/firmware/b5ac411f34994d615dfea504bf5e4fde9423a3b49b3592aaafdbcf27d2d63777`: PASS; `git diff --check`: PASS. Gate 5 and Gate 6 are PASS for non-hardware evidence.
- Physical-device tests: NOT RUN. BLE RF/HARDWARE: `UNVERIFIED — REAL DEVICE REQUIRED`.
- Final Git state: branch `feature/radio-explorer`, HEAD `33d3d1d93a1125b356b47b6d83a7a60121be801e`; implementation and canonical documentation changes remain uncommitted. `.DS_Store` remains preserved as benign untracked metadata. To recover space for Gate 6 builds, the incomplete generated `build/radio-explorer-gate4-production` cache was archived as `/private/tmp/radio-explorer-gate4-production-build.tar.gz` before its workspace copy was removed; verified production build/artifact directories were preserved. No commit, push, tag, publish, release, or flash was performed.
