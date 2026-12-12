# MPDS Project

A local personal finance and monthly budget tracker. This is an AI-generated
engineering demonstration with synthetic records. It is not student work.
Never enter sensitive information or reuse a real password in this demo.

[Windows download](https://github.com/dingking928151/MPDS-Project/releases/tag/v1.0.0) · [中文验收指南](快速开始.md) · [16-page report](docs/MPDS-Report.pdf) · [2:06 walkthrough](docs/MPDS-Demo.mp4) · [Verification](docs/Verification.md)

![Personal finance overview for December 2026](docs/screens/overview.png)

The Windows release is ready to run. Extract the entire ZIP and double-click
**Launch.cmd**. Use **Try demo** to explore six months of synthetic records.
Use **Console.cmd** for the numbered text menu after stopping the browser
service with Ctrl+C. To compile from source, follow the instructions below.

## Build and run

From the repository root in a Windows PowerShell terminal with MSYS2
UCRT64 g++ and mingw32-make on PATH, run:

```powershell
mingw32-make -j4
.\mpds.exe
mingw32-make test
```

The Makefile compiles each source with
`g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -pipe -Iinclude -c`
and links against Windows CNG. Separate relative object names avoid a
MinGW temporary path issue observed with a Chinese Windows username.

Use the public, fictitious account **demo / demo2026**. Choose 6 and enter
**2026-12**. Expect CNY 8,760.00 income, 3,961.50 spending, 4,798.50 net
and 54.8% saved. Menu 4 exports the exact filtered, sorted list to exports/.
To reproduce the test table, run `.\tests.exe > tests/results.csv` in PowerShell 7.

On first run, the four samples are copied to data/. Local changes and exports
are ignored by Git. Keep backups with the app closed. The files contain
readable transactions. Accounts restrict access through this app only.
Passwords use PBKDF2-HMAC-SHA256, 600,000 rounds, with a random 16-byte
salt encoded as 32 ASCII hex characters. Do not store real financial data.

Dates are inclusive, categories and usernames are case-sensitive and values
are in CNY. Recurring rules post on login for the whole current month,
including later dates. Short months use the last valid day. Pausing affects
future postings. Deleting a generated entry retains a hidden marker to avoid
reposting. The app never backfills missed months.

## Graphical workspace (0.2)

Double-click **Launch.cmd** after building, or run `.\mpds.exe --ui`.
**Console.cmd** starts the text menu. Close the active process before switching
interfaces. Press Ctrl+C in the local server window to stop it. The browser tab
alone does not own the server. The app only listens on an ephemeral IPv4
loopback port. UI sessions expire after 30 minutes without API calls.

- Try demo opens December 2026. The sample account saves edits locally.
- Click a category or the income / expense cards to filter the transaction list.
- Choose a row to edit or delete. A separate confirmation protects deletes.
- Pick **Reports → Print / PDF** for the monthly summary.
- Use **Recurring → New rule** and sign in again to post the current month.

The optional browser regression suite uses Node.js, Playwright and Edge
as external test tools. They are not linked into or required to run MPDS.
With Playwright available to Node, run `node tests/ui.cjs` from the project
root. Each run uses new synthetic data under test-scratch/.

## Iteration 0.3

- The original daily chart made small purchases hard to compare with rent.
  Switch between daily totals and a six-month cash flow chart. Select a
  month directly on the chart.
- Before saving a purchase in the selected month, the form previews its
  effect on the category limit, accounting for the old amount on edits.
- Search checks the note and category. ASCII letters match regardless of
  case. Apply edited filters before exporting. The export uses the full
  result set, including other pages.
- "Copy last month" fills gaps without overwriting limits you already set.
- Deleted entries remain in the local CSV and disappear from totals and
  exports. Open Transactions → Recently deleted to restore a record.
  Console options 10 and 11 restore rows and copy budgets.

## Bilingual workspace (0.4)

Use the language switch on the sign-in screen or sidebar for English or
Simplified Chinese. Stored categories, notes, console output and some
low-level errors remain in their original language. See [中文使用与验收](快速开始.md).

Reproduce the 64 C++ checks with `mingw32-make test`. For the other 51,
run `node tests/ui.cjs` (42 browser checks) and `node tests/cross.cjs`
(9 checks across the browser and console). The recorded outputs live in
[tests](tests/). These are automated checks with synthetic data.

## Versions and reflection

| Version | Delivered |
| --- | --- |
| [0.1.0](https://github.com/dingking928151/MPDS-Project/tree/v0.1.0) | Console ledger, storage, reports and 52 checks |
| [0.2.0](https://github.com/dingking928151/MPDS-Project/tree/v0.2.0) | Local graphical workspace and browser checks |
| [0.3.0](https://github.com/dingking928151/MPDS-Project/tree/v0.3.0) | Search, recovery, previews, trend chart and budget reuse |
| [0.4.0](https://github.com/dingking928151/MPDS-Project/tree/v0.4.0) | English and Chinese UI, 115 named checks |
| [1.0.0](https://github.com/dingking928151/MPDS-Project/tree/v1.0.0) | Verified packages, report, screenshots and recorded demo |

A hidden HTML input called id initially masked the editor form ID and stopped
edits from saving. The handler now reads the attribute directly. Browser
check W11 reproduces the original threshold transition. Next time, add the
cross-interface workflow earlier and benchmark full-table saves before
deciding whether the simplicity of CSV still justifies the rewrite cost.

See the [AI-use declaration](docs/AI-USE.md), [blank group form](docs/TEAM.md),
[walkthrough transcript](docs/transcript.md) and [English subtitles](docs/MPDS-Demo.en.srt).

The application targets Windows 10/11 with MinGW-w64. Windows system APIs
provide password derivation, exclusive access to files and local networking.
No third-party application runtime is required.
