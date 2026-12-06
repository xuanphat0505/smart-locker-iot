#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "../config/Config.h"

// Một ngăn trong danh sách cư dân được chọn sau khi khuôn mặt khớp với nhiều kiện
struct FaceSelectItem {
  String packageId;
  int boxNumber;
  long feeDue;
};

// Hành động người dùng thực hiện khi chạm vào màn hình chọn ngăn
enum FaceSelectAction {
  FACE_SELECT_NONE,
  FACE_SELECT_PICK,
  FACE_SELECT_CANCEL
};

// Màn hình chọn ngăn sau nhận diện khuôn mặt: chạm một ngăn để đánh dấu, bấm CONFIRM để mở, có chuyển trang, nút hủy và đồng hồ đếm ngược
class FaceSelectScreen {
public:
  // Nạp danh sách ngăn mới, bỏ ngăn đang đánh dấu và quay về trang đầu
  void setItems(const FaceSelectItem* newItems, int count);

  // Vẽ toàn bộ màn hình chọn ngăn của trang hiện tại
  void draw(TFT_eSPI& tft, unsigned long remainingMs);

  // Vẽ lại số giây còn lại ở góc tiêu đề, chỉ vẽ khi số giây thay đổi
  void drawCountdown(TFT_eSPI& tft, unsigned long remainingMs);

  // Vẽ thông báo đang mở ngăn trong lúc chờ máy chủ phản hồi
  void drawWaiting(TFT_eSPI& tft, int boxNumber);

  // Xử lý chạm: đánh dấu ngăn và chuyển trang ngay tại chỗ, trả về PICK kèm vị trí ngăn khi bấm CONFIRM, hoặc CANCEL
  FaceSelectAction handleTouch(TFT_eSPI& tft, uint16_t x, uint16_t y, unsigned long remainingMs, int& pickedIndex);

  // Lấy ngăn theo vị trí trong danh sách
  const FaceSelectItem& itemAt(int index) const { return items[index]; }

private:
  FaceSelectItem items[FACE_SELECT_MAX_ITEMS];
  int itemCount = 0;
  int page = 0;
  int lastShownSec = -1;
  int selectedIndex = -1;

  // Tổng số trang cần để hiển thị toàn bộ danh sách
  int pageCount() const;

  // Vẽ một dòng ngăn gồm số ngăn bên trái và phí bên phải, dòng đang đánh dấu được tô nổi bật
  void drawRow(TFT_eSPI& tft, int index);

  // Vẽ thanh dưới cùng gồm nút hủy, nút chuyển trang và nút xác nhận
  void drawFooter(TFT_eSPI& tft);

  // Vẽ nút xác nhận, chỉ bật khi đã có ngăn được đánh dấu
  void drawConfirmButton(TFT_eSPI& tft);

  // Đánh dấu một ngăn và chỉ vẽ lại các dòng thay đổi cùng nút xác nhận để tránh nháy màn hình
  void selectItem(TFT_eSPI& tft, int index);
};
