// JSON persistence with a schema version, atomic writes and corruption
// recovery.
#pragma once

#include <filesystem>
#include <string>

#include "supermarket/Status.hpp"
#include "supermarket/Store.hpp"

namespace supermarket {
namespace persistence {

// Bump when the on-disk shape changes; load() migrates older versions.
inline constexpr int kSchemaVersion = 1;

struct LoadOutcome {
    Status status;                    // ok() == false only for an unrecoverable error
    bool fileMissing = false;         // nothing on disk yet: a fresh store
    bool recovered = false;           // the file was unusable and moved aside
    std::string recoveredPath;        // where the bad file went
    std::string note;                 // short explanation for the caller to show
};

// Loads `file` into `store`. A missing file is not an error: the store is left
// empty. A corrupt file is moved to "<file>.corrupt-<timestamp>" so nothing is
// silently overwritten, the store is left empty, and `recovered` is set.
LoadOutcome load(Store& store, const std::filesystem::path& file);

// Writes `file` atomically: temp file in the same directory, flushed, then
// renamed over the target. Creates the directory when needed.
Status save(const Store& store, const std::filesystem::path& file);

// In-memory forms, used by tests and by save().
std::string toJson(const Store& store);
Status fromJson(Store& store, const std::string& text);

}  // namespace persistence
}  // namespace supermarket
