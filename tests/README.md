# Host tests

Host tests cover portable components without Circle or Raspberry Pi hardware.

The initial `sysex_stream_parser_test.cpp` suite checks:
- complete messages and real-time bytes interleaved within SysEx;
- empty messages;
- bounded-buffer overflow and discard-until-end behavior;
- unexpected non-real-time status bytes;
- a new F0 start before the previous message ends.

Run from the repository root:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Hardware-only measurements and Reface DX interoperability results belong in
[the validation log](../docs/VALIDATION.md).
