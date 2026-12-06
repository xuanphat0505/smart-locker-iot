#pragma once

// Chữ lỗi cố định hiển thị trên LCD, chỉ dùng ASCII và tối đa 16 ký tự để vừa font lớn
// Không hiển thị nguyên văn thông báo của máy chủ vì màn hình đặt nơi công cộng và font không có dấu
constexpr const char *ERR_TEXT_INVALID_CODE = "INVALID CODE";
constexpr const char *ERR_TEXT_TRY_LATER = "TRY LATER";
constexpr const char *ERR_TEXT_TOO_MANY_TRIES = "TOO MANY TRIES";
constexpr const char *ERR_TEXT_QR_EXPIRED = "QR EXPIRED";
constexpr const char *ERR_TEXT_STATION_ERROR = "STATION ERROR";
constexpr const char *ERR_TEXT_SERVICE_ERROR = "SERVICE ERROR";
constexpr const char *ERR_TEXT_NO_CONNECTION = "NO CONNECTION";
constexpr const char *ERR_TEXT_PAY_FEE = "PAY FEE TO UNLOCK";
constexpr const char *ERR_TEXT_SESSION_EXPIRED = "SESSION EXPIRED";
