# Magnetic Tape Machine 0.3.0 — GUI hotfix 1 (18 Dec 2026)

Owner reported that MPC One Gen 2 lists 0.3.0 and processes audio, but the GUI is blank. Previous 0.2.0 GUI was reported working. Do not infer a DSP failure or claim physical-device success.

## Confirmed schema defect
SDK docs/ui-reference.md sections 4.4/4.5 require every version-2 Entry to include `"handle remapping": {"version":1,"map":[]}` when no remap is necessary. The 0.3.0 skin generator's helper appended 28 Image and one XYPad entries without that required key. Direct Parameter handles pass through the empty map; no change to parameter bindings is necessary.

Strict validation on the actual distributed packages: 0.2.0 passed all 147 entries; original 0.3.0 failed 29 of 191 entries. The SDK's existing validator did not detect the defect. This is a confirmed schema violation and a plausible cause of the blank GUI; runtime cause remains unconfirmed until physical test.

## Fix
Generate all 29 entries with the mandatory empty remap (key ordering consistent with SDK). No DSP, controls, bindings, artwork, layout, UID, version.xml, manifest or Q-Links changes. Do not increment uiversion: SDK section 2 states 0.1.0.0 is the firmware format limit.

Added recursive strict envelope check to test-native.sh. Local tests: core, performance, 20/20 SDK host simulation, 117 parameters, 15-page preview and skin validator succeeded. Strict check passed 191 entries. Compared generated TUI.json to original distributed TUI.json after applying exactly 29 missing keys: JSON structurally identical. Repackaged the already verified ARM32 and ARM64 0.3.0 binaries (not recompiled for this skin-only fix); every other plugin payload file is byte-identical. ZIP integrity and Drive checksums verified.

## Test on MPC
Copy just TUI.json into existing 0.3.0 Plugin Skins, restart MPC, add a new instance and inspect MAIN, PERFORM and MACHINE. If still blank, isolate XYPad and filmstrip entries individually against a known-working generated-skin baseline; request host log if available. Preserve 0.2.0 outside scanned paths for rollback. Do not label this fixed on hardware until confirmed.

Drive: GUI Fix 1 ZIP https://drive.google.com/file/d/1j-2skVHlCuUN_ptz0GQzZBzy2oDi7gSb/view ; single TUI.json https://drive.google.com/file/d/1GL4bMgQmVyEeXQg5repT0-K3op1nOpel/view.
