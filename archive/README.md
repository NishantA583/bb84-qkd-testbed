# Archive

Earlier sketches, kept unchanged (apart from folder names) to show how the system was built up one piece at a time. See [`../docs/development-log.md`](../docs/development-log.md) for what each stage showed.

The wired sketches in `02_wired_uart` use `Serial2` on GPIO16/17 with crossed TX/RX and a shared ground. Message sketches work in pairs (`alice_X` with `bob_X`), with `eve_eavesdropper_v2` in between for the three-board versions.
