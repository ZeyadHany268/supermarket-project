// Result / error plumbing shared by the whole core.
//
// The core never prints and never exits: every operation that can fail returns
// a Status (or a Result<T>) that the caller decides how to present.
#pragma once

#include <ostream>
#include <string>
#include <utility>

namespace supermarket {

enum class ErrorCode {
    Ok = 0,
    InvalidArgument,
    InvalidDate,
    NotFound,
    ProductNotFound,
    CustomerNotFound,
    OrderNotFound,
    DuplicateCode,
    InsufficientStock,
    EmptyOrder,
    StorageError,
    ParseError,
    NotOwner
};

// Human readable text for a code, used when a caller has no better message.
const char* errorCodeName(ErrorCode code);

inline std::ostream& operator<<(std::ostream& stream, ErrorCode code) {
    return stream << errorCodeName(code);
}

class Status {
public:
    Status() = default;
    Status(ErrorCode code, std::string message)
        : code_(code), message_(std::move(message)) {}

    static Status success() { return Status(); }
    static Status failure(ErrorCode code, std::string message) {
        return Status(code, std::move(message));
    }

    bool ok() const { return code_ == ErrorCode::Ok; }
    explicit operator bool() const { return ok(); }
    ErrorCode code() const { return code_; }
    const std::string& message() const { return message_; }

private:
    ErrorCode code_ = ErrorCode::Ok;
    std::string message_;
};

// A Status that also carries a value on success.
template <class T>
class Result {
public:
    Result(T value) : ok_(true), value_(std::move(value)) {}
    Result(ErrorCode code, std::string message)
        : ok_(false), code_(code), message_(std::move(message)) {}
    Result(Status status)
        : ok_(status.ok()), code_(status.code()), message_(status.message()) {}

    bool ok() const { return ok_; }
    explicit operator bool() const { return ok_; }
    ErrorCode code() const { return code_; }
    const std::string& message() const { return message_; }
    const T& value() const { return value_; }
    T& value() { return value_; }
    T valueOr(T fallback) const { return ok_ ? value_ : std::move(fallback); }

private:
    bool ok_ = false;
    ErrorCode code_ = ErrorCode::Ok;
    std::string message_;
    T value_{};
};

}  // namespace supermarket
