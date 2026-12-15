# Supermarket management system

A supermarket system for customers and an administrator: products in eight
categories, customer registration and login, orders, stock, sales and expiry
reports.

This repository started life as a first-year C++ console assignment: one
2662-line `Source.cpp`, structs, global fixed-size arrays and hand-written text
files. It is now a small C++17 project with the business rules in a library, two
front ends on top of it (command line and Qt Widgets), and a test suite.

## Download a ready build

A Windows build is published on every push to main, so nobody has to install a
compiler to try it:

**https://github.com/ZeyadHany268/supermarket-project/releases/download/windows-latest/supermarket-windows-x64.zip**

Unzip it anywhere and run `supermarket-gui.exe`. Nothing to install: the Qt
runtime and the Visual C++ runtime are inside the zip. Admin login is
`admin` / `1234`, and the data file is created at `data\store.json` next to the
executable, so the unzipped folder is self-contained. `supermarket-cli.exe` is in
the same zip for the console menus.

The zip is built by the "Windows build" workflow in
`.github/workflows/windows.yml`, which can also be run by hand from the Actions
tab. CI uses the `ci-windows` preset (Ninja plus the MSVC environment) so it does
not depend on which Visual Studio version the runner image ships; the
`windows-msvc` preset is the one to open in the Visual Studio IDE. To build it
yourself instead, see "Building on Windows" below.

**Two entry points, one of them dead.** `supermarket project.sln` and its
`.vcxproj` are the *old* console program and still build `Source.cpp`. They are
kept for reference only. The project is the CMake one: open this folder in
Visual Studio (it reads `CMakePresets.json`), CLion or VS Code, or run
`cmake -S . -B build`. Nothing in the .sln reflects the new code.

The original program is kept in `supermarket project/Source.cpp` for reference.
Nothing in the new build uses it.

## Layout

```
include/supermarket/   public headers of the core library
src/                   core library: Store, Product/Customer/Order, JSON, persistence, legacy import
apps/cli/              command line front end (reproduces the original menus)
apps/gui/              Qt 6 Widgets front end
tests/                 test suite, run with ctest
```

The core (`supermarket_core`) contains no `std::cout`, no `std::cin` and no Qt.
Both front ends are thin: they read input, call the store, and render results.

## Building

Needs a C++17 compiler and CMake 3.16 or newer. The GUI additionally needs
Qt 6.2 or newer with the Widgets module.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.7.2/gcc_64
cmake --build build -j
ctest --test-dir build --output-on-failure
```

### Building on Windows

Needs Visual Studio 2022 with the "Desktop development with C++" workload (its
CMake is enough) and Qt 6 for MSVC from the Qt online installer.

```bat
set QT_DIR=C:\Qt\6.7.2\msvc2019_64
cmake --preset windows-msvc
cmake --build --preset windows-msvc
```

That writes `build-vs\Release\supermarket-gui.exe` and
`supermarket-cli.exe`. The GUI links Qt, so copy the Qt runtime next to it once:

```bat
%QT_DIR%\bin\windeployqt.exe --release build-vs\Release\supermarket-gui.exe
```

Then run `build-vs\Release\supermarket-gui.exe`. It keeps its data in
`build-vs\Release\data\store.json`, next to the executable, so the folder is
self-contained: copy it anywhere and the data travels with it.
`supermarket-cli.exe` does not use Qt and needs nothing copied.

Without Qt, use `cmake --preset no-gui`: core, CLI and tests build and run
without it, and the GUI target is skipped with a message rather than an error.

**What has been run, and what has not.** Everything here was built and tested on
Linux (g++ 11, CMake 3.22, Qt 6.7.2). The GUI was rendered headlessly at 100%,
125% and 150% scaling and at 1366x700, the size of a small laptop screen. The
`windows-msvc` preset and the `windeployqt` step follow the documented Qt
workflow but have **not** been run on a Windows machine, so treat them as
untested until the first Windows build.

## The two front ends

Both are thin layers over the same core, so they cannot drift apart.

**Command line** (`supermarket-cli`) reproduces the original menus, numbering
and wording, which is what made it possible to check the refactor against the
old program.

**Qt Widgets** (`supermarket-gui`) is the new face of it:

* sign-in screen with a customer form (id + name, three attempts), an admin
  form and customer registration;
* admin: an overview with stock, customer and revenue cards plus recent orders;
  a product table with search, category filter, add, edit, restock and delete;
  a customer table with search, order history and delete; and a reports page
  with the sales, near-expiry, low-stock and orders-by-customer reports;
* customer: a shop with category, name and price filters and a cart; the cart
  itself with quantity changes and checkout; "my orders" with per-line editing
  and deletion; and the profile editor.

The interface is dark, with a gradient surface and translucent cards, because
that is the look he asked for on other projects. Everything is drawn by the
stylesheet in `apps/gui/Theme.cpp`, so it is one file to change.

Three things keep it identical across machines: the Fusion style is forced, so
the Windows native style cannot repaint parts of the stylesheet; the font chain
is set once on the application (Segoe UI first, then Inter, Noto Sans, Liberation
Sans, DejaVu Sans, Arial); and the minimum window is 980x600, small enough for a
1366x768 laptop and for 150% scaling on a 1920x1080 screen. Long tables scroll
inside their card instead of pushing the window wider.

## Running

```sh
./build/supermarket-gui                       # the desktop app
./build/supermarket-cli                       # menus, same as the old program
./build/supermarket-cli --no-pause            # scripted use: no clearing, no "press enter"
./build/supermarket-cli --data-dir ./mydata   # put store.json somewhere else
./build/supermarket-gui
```

The data file is `store.json` in a `data` folder next to the executable, so the
program works from any drive or folder and a copy of the folder is a backup.

Admin login is still `admin` / `1234`. It is a hard-coded default in
`src/Store.cpp` (`kDefaultAdminUser`, `kDefaultAdminPassword`), exactly as the
original had it. Anyone who runs the program can read it, so treat it as a demo
credential, not a secret.

## The save file

```json
{
  "schemaVersion": 1,
  "products":  [{"code": 1, "name": "lentils", "category": "legumes",
                 "productionDate": {"day": 1, "month": 1, "year": 2025},
                 "expirationDate": {"day": 30, "month": 12, "year": 2026},
                 "price": 25.5, "quantity": 40}],
  "customers": [{"id": 1, "name": "zeyad", "phone": "+201280251155", "location": "cairo"}],
  "orders":    [{"id": 1, "customerId": 1, "total": 51, "lines": [
                 {"productCode": 1, "productName": "lentils",
                  "productionDate": {}, "expirationDate": {},
                  "unitPrice": 25.5, "quantity": 2}]}]
}
```

* `schemaVersion` lets a future build convert an old file instead of guessing.
  A file from a newer build is refused rather than half-read.
* Writes are atomic: the new content goes to `store.json.tmp` and is renamed
  over the old file, so an interrupted save leaves the previous one intact.
* A file that cannot be parsed is moved to `store.json.corrupt-<timestamp>` and
  the program starts empty. It never overwrites data it could not read.
* A missing file is normal: the store starts empty.
* `total` is written for readability but always recomputed from the lines on
  load, so it cannot drift from the line prices.

## Bringing over the old data

The old program kept four text files in `D:\final sp project\data files\`. Copy
that folder next to the new executable (or anywhere) and run:

```sh
./build/supermarket-cli --import-legacy "/path/to/data files"
```

It reads whichever of the four files exist, reports how many records it took and
every line it had to skip, then writes `store.json`. Details worth knowing:

* `allproductsdatawithoutcategory.txt` is the source of truth for products,
  because it is the file the old program actually used. If it is missing or
  empty, the eight category blocks in `productsdatafile.txt` are used instead.
* Names containing spaces are recovered: fields are read from the right, so the
  name is whatever is left in the middle. (The old program could not produce
  such a name, but a hand-edited file can.)
* Duplicate or missing product codes and customer ids are renumbered, order
  lines are remapped to the new codes, and each renumbering is reported.
* An order whose saved total disagrees with its own lines is imported with the
  recalculated total, and the disagreement is reported.
* CRLF line endings and a UTF-8 BOM are handled.
* An order for a customer who is no longer in the customers file is kept, and
  reported.

## Tests

`ctest` runs five suites, 55 checks in total:

| suite | covers |
| --- | --- |
| `store.rules` | validation, stable codes, stock accounting, order totals, ownership, expiry window, reports |
| `json.format` | parsing, escaping, unicode, numbers, malformed input |
| `persistence.round-trip` | save/load, missing file, corrupt file recovery, schema version, id continuity |
| `legacy.import` | the old text formats, fallbacks, renumbering, warnings |
| `cli.behaviour` | the actual binary, driven with scripted input, then its save file inspected |

The suites are plain C++ with a tiny assertion header; nothing to install.

The GUI is not covered by ctest, because a widget test needs a display. It has a
developer aid instead: `supermarket-gui --screenshot <dir>` renders every page to
PNG and exits, which is how the screens were reviewed headlessly
(`QT_QPA_PLATFORM=offscreen`). On an empty store it seeds a demo dataset first,
so it never runs against real data by accident.

## What changed, and why

Every feature of the original is still here: the four-item main menu, customer
login with three attempts, the thirteen-item customer dashboard, the
fourteen-item admin panel, product CRUD, search, price filter, browse by
category, near-expiry and low-stock reports, sales report, order statistics,
customer search, view and delete, order create/review/modify/delete, profile
edit, and persistence.

The structure is what changed:

* **No globals.** One `Store` owns products, customers and orders and enforces
  the rules. `loginId` became `Session::currentCustomerId` in the front end.
* **One copy of each product.** The old program kept every product twice, in
  `allproductsdata` and again inside a category array, with
  `apllyChangesToCategories()` re-syncing them after each change (and skipping
  the re-sync after a restock, which is exactly the kind of bug that duplication
  invites). A category is now a field on the product.
* **No fixed-size arrays.** `std::vector`, no 20/50/100/15 limits, no
  `maxNumOfProductsInOrder`.
* **No console I/O in the rules.** That is what makes the GUI possible.
* **Validation at the boundary.** Empty names, negative prices, negative
  quantities, impossible dates (31 February), expiry before production, a
  non-numeric menu choice, a quantity larger than the stock: each gets a clear
  message and no state change. The old code read straight into its arrays.
* **JSON instead of eight writers.** `SaveCustomerData`, `SaveCategoryProducts`,
  `SaveAllProducts` and `SaveOrders` each wrote the same fields by hand, eight
  times over for the categories.

### Deliberate behaviour differences

These are fixes, but they are visible, so they are listed rather than buried.

1. **Order ids** start at 1 and are always `max + 1`. The old code started
   `orderCount` at 1, so the first order was number 2, and after loading a file
   the next order could reuse an existing id.
2. **Product codes are stable.** The old code used the array position as the
   code and renumbered every later product on delete, which silently repointed
   existing order lines at other products.
3. **Removing an order line or changing its quantity restocks the product on
   that line.** The old code used the line's position in the order as an index
   into the product array, so it restocked whatever product sat at that position.
4. **Customer ids are never reused.** Deleting a customer used to blank the
   record in place, so the next registration took over that id and inherited the
   deleted customer's order history.
5. **The expiry window uses real days.** The old formula was
   `(y2-y1)*365 + (m2-m1)*30 + (d2-d1)`; it is now exact calendar days. The
   window itself is unchanged: a product expiring today, or already expired, is
   still not listed.
6. **Saving happens after every change**, not only on exit from the main menu,
   so a crash or a closed window no longer loses the session.
7. **Input is read a line at a time**, so a product or customer name can contain
   a space. The old `cin >> name` stopped at the first space, which is also why
   one space in a name corrupted the old text files. Every prompt re-asks on
   input it cannot use instead of reading garbage.
8. **An order with no items is not created.** The old code stored an empty order
   if you pressed 0 at the first "product code" prompt.
9. **Category names come from the eight fixed categories.** The old program
   displayed whatever the first line of each block in `productsdatafile.txt`
   said (the code comments mislabelled all of them "Fish").
10. **`system("cls")` and `system("pause")` are gone**, which is what made the
    old build Windows-only. `--no-pause` gives scripted use.
11. **Product search is unchanged**: still an exact, case-sensitive match on the
    whole name, first hit only.

### Not carried over

* The Visual Studio project files still describe the original console program.
  Build the new sources with CMake instead (Visual Studio, CLion and VS Code all
  open a CMake folder directly).
* The committed build output (`x64/`, `.vs/`, `.obj`, `.pdb`, `.exe`) is no
  longer tracked. The files are still in the history if you want them.
