#include <Arduino.h>
#include <WiFi.h>
#include "config/Config.h"
#include "box/BoxController.h"
#include "network/NetworkManager.h"
#include "mqtt/MqttManager.h"
#include "ble/BleManager.h"
#include "display/DisplayManager.h"
#include "api/ApiClient.h"

// Khởi tạo các module thành phần của tủ thông minh
BoxController boxController;
MqttManager mqttManager(boxController);
BleManager bleManager;
DisplayManager displayManager;

#ifndef DISABLE_SERIAL_UNLOCK
// Đọc phím số 1/2/3 từ terminal Serial và mở solenoid của ngăn tương ứng để test khi lắp đặt
void handleSerialUnlock()
{
  while (Serial.available() > 0)
  {
    char key = Serial.read();
    if (key < '1' || key > '9')
      continue;

    int box = key - '0';
    if (!boxController.hasBox(box))
    {
      Serial.printf("[SERIAL_TEST] Ngăn #%d không tồn tại\n", box);
      continue;
    }

    Serial.printf("[SERIAL_TEST] Nhận phím %c -> Mở solenoid ngăn #%d\n", key, box);
    if (!boxController.unlock(box, 5000))
    {
      Serial.printf("[SERIAL_TEST] Không mở được ngăn #%d\n", box);
    }
  }
}
#endif

// Xử lý kết quả nhận hàng từ máy chủ dùng chung cho OTP và chọn ngăn sau Face ID: hiện QR thanh toán, mở ngăn hoặc báo lỗi
void handlePickupResult(const OtpVerifyResult &res, const char *tag)
{
  if (res.requiresPayment)
  {
    int targetBox = res.boxNumber;
    if (!boxController.hasBox(targetBox))
    {
      Serial.printf("%s Server trả số ngăn không hợp lệ: %d\n", tag, targetBox);
      displayManager.showError("BOX UNAVAILABLE");
      return;
    }
    Serial.printf("%s Yêu cầu thanh toán cước phí: %d VNĐ cho Ngăn #%d (Order #%ld)\n",
                  tag, res.feeAmount, targetBox, res.orderCode);
    displayManager.showPaymentQr(targetBox, res.feeAmount, res.orderCode,
                                 res.qrPayload.c_str(), res.errorMessage.c_str());
  }
  else if (res.success)
  {
    int targetBox = res.boxNumber;
    Serial.printf("%s Xác thực thành công từ Server -> Mở Ngăn #%d\n", tag, targetBox);
    if (!boxController.unlock(targetBox, 5000))
    {
      displayManager.showError("BOX UNAVAILABLE");
      return;
    }
    displayManager.showSuccess(targetBox);
    mqttManager.publishStatus("DOOR_UNLOCKED", targetBox);
  }
  else
  {
    Serial.printf("%s Xác thực thất bại: %s -> Hiển thị lỗi\n", tag, res.errorMessage.c_str());
    displayManager.showError(res.errorMessage.c_str());
  }
}

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== SMART LOCKER IOT CONTROLLER ===");

  displayManager.begin();
  boxController.begin();
#ifdef BOX_SELFTEST
  boxController.runRelaySelfTest();
#endif

  // Hiển thị màn hình kết nối WiFi trước khi thực sự kết nối
  displayManager.showWifiConnecting(WIFI_SSID);
  unsigned long wifiStartTime = millis();

  // Kết nối WiFi kèm cập nhật animation màn hình
  // Trong lúc chờ WiFi vẫn nhận phím 1/2/3 và cập nhật relay để test solenoid được kể cả khi WiFi lỗi
  NetworkManager::connectWifi([&]()
                              {
    displayManager.update();
    boxController.update();
#ifndef DISABLE_SERIAL_UNLOCK
    handleSerialUnlock();
#endif
  });

  // Cập nhật giao diện dựa trên kết quả kết nối WiFi
  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("[DISPLAY] WiFi connected -> Giữ animation hiển thị đủ thời gian tối thiểu");
    while (millis() - wifiStartTime < WIFI_CONNECT_MIN_DISPLAY_MS)
    {
      displayManager.update();
      delay(50);
    }
    displayManager.showIdle();
  }
  else
  {
    Serial.println("[DISPLAY] WiFi failed -> Show error screen");
    displayManager.showWifiFailed(WIFI_SSID);
  }

  mqttManager.begin();
  bleManager.begin(LOCKER_CODE);

  // Cấu hình chân GPIO điều khiển và nhận phản hồi từ module ESP32-CAM
  pinMode(CAM_TRIGGER_PIN, OUTPUT);
  digitalWrite(CAM_TRIGGER_PIN, LOW);
  pinMode(CAM_STATUS_PIN, INPUT_PULLDOWN);

  // Đăng ký callback khi đếm ngược 3s hoàn tất để gửi xung kích hoạt chụp ảnh cho ESP32-CAM
  displayManager.setOnFaceTrigger([]()
                                  {
    Serial.println("[KIOSK_FACE] Đếm ngược hoàn tất -> Phát xung kích hoạt chụp cho ESP32-CAM");
    digitalWrite(CAM_TRIGGER_PIN, HIGH);
    delay(80);
    digitalWrite(CAM_TRIGGER_PIN, LOW); });

  // Đăng ký callback khi người dùng nhập đủ 6 ký tự mã OTP trên màn hình Kiosk
  displayManager.setOnOtpSubmit([](const String &pin)
                                {
    Serial.printf("[KIOSK_OTP] Người dùng nhập mã OTP: %s -> Gửi yêu cầu xác thực API\n", pin.c_str());

    // Gửi yêu cầu xác thực mã OTP lên máy chủ Backend NestJS
    OtpVerifyResult res = ApiClient::verifyPickupOtp(LOCKER_CODE, pin.c_str());
    handlePickupResult(res, "[KIOSK_OTP]"); });

  // Đăng ký callback khi cư dân chọn một ngăn sau nhận diện khuôn mặt để gửi lựa chọn lên máy chủ
  displayManager.setOnFaceSelect([](const FaceSelectItem &item)
                                 {
    Serial.printf("[KIOSK_FACE] Cư dân chọn Ngăn #%d -> Gửi xác nhận lên máy chủ\n", item.boxNumber);
    OtpVerifyResult res = ApiClient::confirmFacePickup(LOCKER_CODE, item.packageId.c_str());
    handlePickupResult(res, "[KIOSK_FACE]"); });
}

void loop()
{
  displayManager.update();
  boxController.update();
#ifndef DISABLE_SERIAL_UNLOCK
  handleSerialUnlock();
#endif
  NetworkManager::maintainConnection();
  mqttManager.update();

  // Kiểm tra tín hiệu báo lỗi từ ESP32-CAM khi đang chờ xác thực khuôn mặt
  if (displayManager.getCurrentState() == STATE_FACE_PROCESSING)
  {
    if (digitalRead(CAM_STATUS_PIN) == HIGH)
    {
      Serial.println("[KIOSK_FACE] Nhan tin hieu loi tu ESP32-CAM -> Hien thi thong bao");
      displayManager.showError("FACE NOT RECOGNIZED");
    }
  }

  // Quét cảm biến của mọi ngăn, mỗi sự kiện được báo kèm số ngăn của chính cảm biến vừa đổi trạng thái
  boxController.pollSensors([](int box, BoxEvent event)
                            {
    switch (event) {
      case BOX_DOOR_CLOSED:
        Serial.printf("[SENSOR] Ngăn #%d: cánh cửa vừa được đóng kín!\n", box);
        mqttManager.publishStatus("DOOR_CLOSED", box);

        // Quay về màn hình chờ khi người dùng đóng kín cửa của đúng ngăn vừa được mở
        if (displayManager.getCurrentState() == STATE_SUCCESS &&
            displayManager.getCurrentUnlockedBox() == box) {
          displayManager.showIdle();
        }
        break;
      case BOX_DOOR_OPENED:
        Serial.printf("[SENSOR] Ngăn #%d: cánh cửa vừa được bật mở!\n", box);
        mqttManager.publishStatus("DOOR_OPENED", box);
        break;
      case BOX_ITEM_DETECTED:
        Serial.printf("[SENSOR] Ngăn #%d: cảm biến IR phát hiện bưu phẩm!\n", box);
        mqttManager.publishStatus("ITEM_DETECTED", box);
        break;
      case BOX_ITEM_REMOVED:
        Serial.printf("[SENSOR] Ngăn #%d đã trống!\n", box);
        mqttManager.publishStatus("ITEM_REMOVED", box);
        break;
    } });

#ifdef BOX_SELFTEST
  boxController.printSensorSnapshot();
#endif
}
