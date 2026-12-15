#include "supermarket/Status.hpp"

namespace supermarket {

const char* errorCodeName(ErrorCode code) {
    switch (code) {
        case ErrorCode::Ok: return "ok";
        case ErrorCode::InvalidArgument: return "invalid argument";
        case ErrorCode::InvalidDate: return "invalid date";
        case ErrorCode::NotFound: return "not found";
        case ErrorCode::ProductNotFound: return "product not found";
        case ErrorCode::CustomerNotFound: return "customer not found";
        case ErrorCode::OrderNotFound: return "order not found";
        case ErrorCode::DuplicateCode: return "duplicate identifier";
        case ErrorCode::InsufficientStock: return "insufficient stock";
        case ErrorCode::EmptyOrder: return "empty order";
        case ErrorCode::StorageError: return "storage error";
        case ErrorCode::ParseError: return "parse error";
        case ErrorCode::NotOwner: return "not the owner";
    }
    return "unknown";
}

}  // namespace supermarket
