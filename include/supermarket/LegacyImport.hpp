// One-way import of the text files the original console program wrote.
//
// The old program kept four files in "D:\final sp project\data files\":
//   custmerdatafile.txt               id name phone location
//   productsdatafile.txt              eight blocks: category line, product lines, blank line
//   allproductsdatawithoutcategory.txt  one product per line
//   ordersdatafile.txt                one order per line, fixed field count
// Products were written twice (the category blocks and the all-products file);
// the all-products file is the source of truth because it is the one the old
// program read into the array that everything else used.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "supermarket/Status.hpp"
#include "supermarket/Store.hpp"

namespace supermarket {
namespace legacy {

inline constexpr const char* kCustomerFile = "custmerdatafile.txt";
inline constexpr const char* kCategoryFile = "productsdatafile.txt";
inline constexpr const char* kAllProductsFile = "allproductsdatawithoutcategory.txt";
inline constexpr const char* kOrdersFile = "ordersdatafile.txt";

struct ImportReport {
    int customersImported = 0;
    int productsImported = 0;
    int ordersImported = 0;
    int orderLinesDropped = 0;
    bool usedAllProductsFile = false;
    bool usedCategoryFileFallback = false;
    std::vector<std::string> filesUsed;
    std::vector<std::string> filesMissing;
    std::vector<std::string> warnings;
};

// Reads whichever of the four files exist in `dir` into `store`. On failure the
// store is left untouched. Names may contain spaces in the old files only by
// accident, but the parser recovers them anyway (fields are read from the
// right, so the name is whatever is left in the middle).
Status importDirectory(Store& store, const std::filesystem::path& dir, ImportReport& report);

// Parses a single legacy line. Exposed for tests.
struct LegacyProductLine {
    int code = 0;
    std::string name;
    std::string category;
    Date productionDate;
    Date expirationDate;
    double price = 0.0;
    int quantity = 0;
};
bool parseProductLine(const std::string& line, LegacyProductLine& out, std::string& error);

}  // namespace legacy
}  // namespace supermarket
