# Verification record

The runs used Windows, MSYS2 UCRT64 g++ 16.1.0, mingw32-make, Microsoft
Edge and Node.js 24.18.0. The application itself has no Node.js dependency.

| Check | Procedure | Evidence |
| --- | --- | --- |
| Clean build | Clone the tag, run `mingw32-make -j4 mpds.exe tests.exe` in the root | Warnings are errors, both targets linked |
| C++ behaviour | Run `.\tests.exe` | [64 actual and expected results](../tests/results.csv) |
| Browser | Run `node tests/ui.cjs` | [42 assertions](../tests/ui-results.txt) |
| Cross-interface | Run `node tests/cross.cjs` | [9 assertions](../tests/cross-results.txt) |
| Console benchmark | Sign in as demo and choose 6 for December 2026 | [Captured text](console-transcript.txt) |
| Graphical benchmark | Use a fresh sample copy and select Try demo | [Overview](screens/overview.png), [Chinese UI](screens/overviewZH.png), [narrow viewport](screens/mobileZH.png) |
| Receipt at the limit | Save a Food expense of 162.00 for 2026-12-12 | [Filtered rows](screens/food.png), [threshold](screens/focus-limit.png) |
| Monthly output | Visit Reports before any edits | [Report screen](screens/reports.png) |

Browser checks require Playwright resolvable by Node and Edge installed.
They run a separate copy of the samples in test-scratch/ by default. The
C++ test suite creates a randomly named subdirectory and removes it only
after success. Tests do not operate on your live data folder.

## Why the benchmark changes in the recording

The three starting Food entries total 738.00. Adding a 162.00 dinner reaches
900.00 exactly. Editing it to 150.00 makes the total 888.00. Deleting and
restoring the purchase leaves the final net at 4,648.50. The demonstration
uses a separate temporary ledger. The source samples retain the original
net of 4,798.50.

## Rebuild the documentation

Run `python docs/build_report.py` from the project root on Windows with
ReportLab, Pillow, pypdf and Windows fonts (Segoe UI, Georgia, Consolas).
It reads the actual code snippets, screenshots and CSV results and writes
`build/MPDS-Report.pdf`. This step is independent of building the app.
The PDF contains 28 blank form fields. Use a PDF reader with form support.
The embedded standard form font is intended for Latin text. The Markdown
[contribution template](TEAM.md) can be edited in other writing systems.

## Limitations and next experiments

- A single process owns the data folder. Separate tabs may show stale data
  until refreshed. A later edit of the same record wins.
- The on-disk tables are readable. There is no bank connection, encryption
  of transaction data, synchronisation or secure deletion.
- One-file replacement guards each mutation. It does not guarantee recovery
  after hardware failure. Restore from a closed-app backup in that case.
- The local server is intended only for a trusted desktop session. It has
  no remote access feature. Avoid using real financial or identity data.
- The screen-size checks exercise Edge viewports. They are not physical
  phone tests. Further evaluation should include user testing and larger
  ledger benchmarks before a different data store is chosen.
