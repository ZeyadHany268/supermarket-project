// Entry point of the Qt Widgets front end.

#include <cstdlib>
#include <cstring>
#include <filesystem>

#include <QApplication>
#include <QFont>
#include <QMessageBox>

#include "MainWindow.h"
#include "Session.h"
#include "Theme.h"
#include "supermarket/LegacyImport.hpp"
#include "supermarket/Persistence.hpp"

namespace {

namespace fs = std::filesystem;

void printUsage() {
    std::printf(
        "Online Supermarket (Qt front end)\n\n"
        "Usage: supermarket-gui [options]\n\n"
        "  --data-dir <path>       Where store.json lives (default: <program folder>/data)\n"
        "  --data-file <path>      Use this exact save file\n"
        "  --import-legacy <path>  Import the old text files from this folder, then save\n"
        "  --screenshot <dir>      Developer aid: render every page to PNG and exit\n"
        "  --screenshot-size WxH   Window size for --screenshot (default 1360x860)\n"
        "  --help                  Show this message\n");
}

fs::path defaultDataDirectory(const char* argv0) {
    std::error_code ignored;
    fs::path executable = fs::absolute(argv0 == nullptr ? "supermarket-gui" : argv0, ignored);
    if (ignored) executable = fs::path(argv0 == nullptr ? "." : argv0);
    fs::path folder = executable.parent_path();
    if (folder.empty()) folder = fs::current_path(ignored);
    return folder / "data";
}

// A small, realistic dataset so the screenshot walk shows real content. Only
// used with --screenshot, and only when the store is empty.
void seedDemoData(supermarket::Store& store) {
    struct Seed {
        const char* name;
        const char* category;
        double price;
        int quantity;
        int producedInDays;
        int expiresInDays;
    };
    const Seed seeds[] = {
        {"red lentils", "legumes", 32.5, 40, -60, 400},
        {"chickpeas", "legumes", 28.0, 3, -40, 18},
        {"white beans", "legumes", 24.75, 22, -30, 300},
        {"basmati rice", "rice", 64.0, 18, -20, 500},
        {"short grain rice", "rice", 42.0, 4, -90, 12},
        {"brown rice", "rice", 55.5, 12, -10, 420},
        {"tuna in oil", "fish", 38.0, 26, -120, 600},
        {"sardines", "fish", 21.0, 2, -150, 25},
        {"smoked salmon", "fish", 240.0, 5, -5, 9},
        {"tomato paste", "sauces", 18.5, 60, -45, 365},
        {"mayonnaise", "sauces", 45.0, 14, -25, 200},
        {"soy sauce", "sauces", 62.0, 7, -80, 540},
        {"dark chocolate", "sweets", 75.0, 30, -15, 240},
        {"date bars", "sweets", 36.0, 1, -60, 40},
        {"mint candy", "sweets", 12.0, 90, -100, 600},
        {"chickpea cans", "canned", 19.0, 48, -200, 700},
        {"sweet corn", "canned", 23.5, 9, -110, 500},
        {"dish soap", "cleaning", 34.0, 25, -70, 800},
        {"floor cleaner", "cleaning", 58.0, 6, -30, 620},
        {"glass spray", "cleaning", 41.0, 0, -50, 300},
        {"oat milk", "newproducts", 68.0, 11, -8, 60},
        {"peanut butter", "newproducts", 89.0, 16, -12, 200},
    };

    const QDate today = QDate::currentDate();
    for (const Seed& seed : seeds) {
        supermarket::ProductInput input;
        input.name = seed.name;
        input.category = seed.category;
        input.price = seed.price;
        input.quantity = seed.quantity;
        const QDate produced = today.addDays(seed.producedInDays);
        const QDate expires = today.addDays(seed.expiresInDays);
        input.productionDate = theme::toStoreDate(produced);
        input.expirationDate = theme::toStoreDate(expires);
        store.addProduct(input);
    }

    const int zeyad = store.registerCustomer("zeyad", "+201280251155", "cairo").value();
    const int mona = store.registerCustomer("mona", "+201000000001", "giza").value();
    store.registerCustomer("karim", "+201000000002", "alexandria");

    store.createOrder(zeyad, {{1, 2}, {4, 1}});
    store.createOrder(zeyad, {{7, 3}, {10, 2}, {13, 1}});
    store.createOrder(mona, {{16, 4}, {18, 1}});
    store.createOrder(zeyad, {{21, 2}});
}

}  // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    // One style everywhere: Fusion paints every control itself, so Windows'
    // native style cannot override parts of the stylesheet. Set before any
    // widget exists.
    QApplication::setStyle("Fusion");

    // One font chain everywhere: Segoe UI on Windows, then whatever is closest
    // on other systems, so text does not reflow differently per machine.
    QFont font;
    font.setFamilies({"Segoe UI", "Inter", "Noto Sans", "Liberation Sans", "DejaVu Sans",
                      "Arial", "sans-serif"});
    font.setStyleHint(QFont::SansSerif);
    font.setPointSize(10);
    QApplication::setFont(font);

    app.setApplicationName("Online Supermarket");
    app.setStyleSheet(theme::styleSheet());

    fs::path dataDirectory = defaultDataDirectory(argc > 0 ? argv[0] : nullptr);
    fs::path dataFileOverride;
    fs::path legacyDirectory;
    QString screenshotDirectory;
    QSize screenshotSize(1360, 860);
    bool importLegacy = false;

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        auto nextValue = [&](const char* name) -> std::string {
            if (index + 1 >= argc) {
                std::fprintf(stderr, "Missing value for %s\n", name);
                std::exit(2);
            }
            return argv[++index];
        };
        if (argument == "--data-dir") {
            dataDirectory = nextValue("--data-dir");
        } else if (argument == "--data-file") {
            dataFileOverride = nextValue("--data-file");
        } else if (argument == "--import-legacy") {
            legacyDirectory = nextValue("--import-legacy");
            importLegacy = true;
        } else if (argument == "--screenshot") {
            screenshotDirectory = QString::fromStdString(nextValue("--screenshot"));
        } else if (argument == "--screenshot-size") {
            const std::string value = nextValue("--screenshot-size");
            const std::size_t separator = value.find('x');
            if (separator == std::string::npos) {
                std::fprintf(stderr, "--screenshot-size wants WIDTHxHEIGHT\n");
                return 2;
            }
            screenshotSize = QSize(std::atoi(value.substr(0, separator).c_str()),
                                   std::atoi(value.substr(separator + 1).c_str()));
            if (screenshotSize.width() < 800 || screenshotSize.height() < 600) {
                std::fprintf(stderr, "--screenshot-size is too small\n");
                return 2;
            }
        } else if (argument == "--help" || argument == "-h") {
            printUsage();
            return 0;
        } else {
            std::fprintf(stderr, "Unknown option: %s\n", argument.c_str());
            printUsage();
            return 2;
        }
    }

    AppSession session;
    session.dataFile = dataFileOverride.empty() ? (dataDirectory / "store.json") : dataFileOverride;

    const supermarket::persistence::LoadOutcome outcome =
        supermarket::persistence::load(session.store, session.dataFile);
    if (!outcome.status.ok()) {
        QMessageBox::critical(nullptr, "Could not start",
                              QString::fromStdString(outcome.status.message()));
        return 1;
    }
    if (outcome.recovered) {
        QMessageBox::warning(nullptr, "Save file recovered",
                             QString::fromStdString(outcome.note));
    }

    if (importLegacy) {
        supermarket::legacy::ImportReport report;
        const supermarket::Status status =
            supermarket::legacy::importDirectory(session.store, legacyDirectory, report);
        if (!status.ok()) {
            QMessageBox::critical(nullptr, "Import failed",
                                  QString::fromStdString(status.message()));
            return 1;
        }
        session.save();
        QString summary = QString("Imported %1 customers, %2 products and %3 orders.")
                              .arg(report.customersImported)
                              .arg(report.productsImported)
                              .arg(report.ordersImported);
        for (const std::string& warning : report.warnings) {
            summary += "\n- " + QString::fromStdString(warning);
        }
        QMessageBox::information(nullptr, "Import finished", summary);
    }

    const bool screenshotMode = !screenshotDirectory.isEmpty();
    if (screenshotMode && session.store.isEmpty()) {
        seedDemoData(session.store);
        session.save();
    }

    MainWindow window(session);
    window.show();
    QApplication::processEvents();

    if (screenshotMode) {
        window.captureScreenshots(screenshotDirectory, screenshotSize);
        return 0;
    }
    return app.exec();
}
