# Correctness tests

These tests exercise the legacy CLI through deterministic input and output.
They are a safety net for the performance work. A faster engine is not an
improvement if it changes matching, expiry, IOC, or accounting behavior.

Run them after building an executable:

```powershell
python tests/run_tests.py --executable .\main-clang.exe
```

The test runner uses only the Python standard library.

After building both executables, compare fill-level behavior with:

```powershell
python tests/compare_engines.py --reference .\main-clang.exe --threaded .\threaded-clang.exe --workers 2
```
