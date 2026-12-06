#pragma once
#include <Arduino.h>

// Kết quả xác thực mã OTP nhận hàng từ máy chủ
struct OtpVerifyResult {
  bool success;
  int boxNumber;
  String errorMessage;
  bool requiresPayment;
  int feeAmount;
  long orderCode;
  String qrPayload;
  String paymentUrl;
};

// Quản lý các yêu cầu gọi REST API tới máy chủ Backend
class ApiClient {
public:
  // Gửi mã OTP và mã trạm tủ lên máy chủ Backend để xác thực mở khóa bưu kiện
  static OtpVerifyResult verifyPickupOtp(const char* lockerCode, const char* pinCode);

  // Gửi ngăn cư dân đã chọn sau nhận diện khuôn mặt, kết quả có cùng dạng với xác thực OTP
  static OtpVerifyResult confirmFacePickup(const char* lockerCode, const char* packageId);

private:
  // Gửi yêu cầu nhận hàng tới đường dẫn cho trước và đọc kết quả mở tủ, yêu cầu thanh toán hoặc lỗi
  static OtpVerifyResult postPickupRequest(const char* path, const String& requestBody);
};
