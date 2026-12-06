#include "ApiClient.h"
#include "../config/Config.h"
#include "ErrorTexts.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

// Ánh xạ mã lỗi ổn định của máy chủ sang chữ ngắn trên LCD, mã lạ thì dựa vào mã HTTP
static const char* mapErrorToDisplayText(const String& code, int httpCode) {
  if (code == "CODE_INVALID") return ERR_TEXT_INVALID_CODE;
  if (code == "PICKUP_LOCKED") return ERR_TEXT_TRY_LATER;
  if (code == "QR_PROOF_EXPIRED") return ERR_TEXT_QR_EXPIRED;
  if (code == "LOCKER_NOT_FOUND") return ERR_TEXT_STATION_ERROR;
  if (code == "SELECTION_EXPIRED") return ERR_TEXT_SESSION_EXPIRED;
  if (httpCode == 429) return ERR_TEXT_TOO_MANY_TRIES;
  if (httpCode >= 500) return ERR_TEXT_SERVICE_ERROR;
  return ERR_TEXT_INVALID_CODE;
}

// Gửi mã OTP và mã trạm tủ lên máy chủ Backend để xác thực mở khóa bưu kiện
OtpVerifyResult ApiClient::verifyPickupOtp(const char* lockerCode, const char* pinCode) {
  JsonDocument reqDoc;
  reqDoc["lockerCode"] = lockerCode;
  reqDoc["pinCode"] = pinCode;
  String requestBody;
  serializeJson(reqDoc, requestBody);
  return postPickupRequest("/packages/pickup/otp", requestBody);
}

// Gửi ngăn cư dân đã chọn sau nhận diện khuôn mặt lên máy chủ để mở tủ hoặc nhận yêu cầu thanh toán
OtpVerifyResult ApiClient::confirmFacePickup(const char* lockerCode, const char* packageId) {
  JsonDocument reqDoc;
  reqDoc["lockerCode"] = lockerCode;
  reqDoc["packageId"] = packageId;
  String requestBody;
  serializeJson(reqDoc, requestBody);
  return postPickupRequest("/packages/pickup/face/confirm", requestBody);
}

// Gửi yêu cầu nhận hàng kèm API key của trạm và phân loại phản hồi thành mở tủ, cần thanh toán hoặc lỗi
OtpVerifyResult ApiClient::postPickupRequest(const char* path, const String& requestBody) {
  OtpVerifyResult result = { false, 0, ERR_TEXT_NO_CONNECTION, false, 0, 0, "", "" };

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[API] WiFi chưa được kết nối");
    result.errorMessage = ERR_TEXT_NO_CONNECTION;
    return result;
  }

  String url = String(API_SERVER_URL) + path;
  Serial.print("[API] Đang gửi yêu cầu xác thực tới: ");
  Serial.println(url);

  HTTPClient http;
  WiFiClient client;
  WiFiClientSecure secureClient;

  if (url.startsWith("https://")) {
    secureClient.setInsecure();
    http.begin(secureClient, url);
  } else {
    http.begin(client, url);
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-api-key", LOCKER_API_KEY);
  http.addHeader("ngrok-skip-browser-warning", "true");
  http.setTimeout(4000);

  int httpCode = http.POST(requestBody);
  Serial.printf("[API] Mã phản hồi HTTP: %d\n", httpCode);

  if (httpCode > 0) {
    String response = http.getString();
    // Không in nội dung phản hồi vì có thể chứa mã thanh toán và thông tin đơn hàng
    Serial.printf("[API] Độ dài phản hồi: %u byte\n", (unsigned)response.length());

    JsonDocument resDoc;
    DeserializationError err = deserializeJson(resDoc, response);

    if (httpCode == 200 || httpCode == 201) {
      if (resDoc["requiresPayment"] | false) {
        result.success = false;
        result.requiresPayment = true;
        result.boxNumber = resDoc["boxNumber"] | 0;
        result.feeAmount = resDoc["feeAmount"] | 0;
        result.orderCode = resDoc["orderCode"] | 0;
        result.qrPayload = resDoc["qrPayload"].as<String>();
        result.paymentUrl = resDoc["paymentUrl"].as<String>();
        result.errorMessage = ERR_TEXT_PAY_FEE;
      } else {
        result.success = true;
        result.requiresPayment = false;
        result.boxNumber = resDoc["boxNumber"] | resDoc["package"]["boxNumber"] | 0;
        result.errorMessage = "";
      }
    } else {
      result.success = false;
      String errorCode = "";
      if (err == DeserializationError::Ok && resDoc["code"].is<const char*>()) {
        errorCode = resDoc["code"].as<String>();
      }
      Serial.printf("[API] Mã lỗi máy chủ: %s\n", errorCode.c_str());

      result.errorMessage = mapErrorToDisplayText(errorCode, httpCode);
    }
  } else {
    Serial.printf("[API] Lỗi kết nối HTTP: %s\n", http.errorToString(httpCode).c_str());
    result.errorMessage = ERR_TEXT_SERVICE_ERROR;
  }

  http.end();
  return result;
}
