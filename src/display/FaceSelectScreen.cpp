#include "FaceSelectScreen.h"
#include "DisplayColors.h"

// Bố cục: thanh tiêu đề cao 30, tối đa 4 dòng ngăn mỗi trang, thanh nút dưới cùng gồm CANCEL, chuyển trang và CONFIRM
static const int ROWS_PER_PAGE = 4;
static const int ROW_X = 10;
static const int ROW_W = 300;
static const int ROW_TOP = 38;
static const int ROW_H = 36;
static const int ROW_GAP = 6;
static const int FOOTER_Y = 206;
static const int FOOTER_H = 30;
static const int CANCEL_X = 10;
static const int CANCEL_W = 90;
static const int PREV_X = 108;
static const int NEXT_X = 156;
static const int PAGE_BTN_W = 40;
static const int CONFIRM_X = 204;
static const int CONFIRM_W = 106;

// Định dạng số tiền có dấu phẩy ngăn cách hàng nghìn, ví dụ 10000 thành "10,000 VND"
static void formatVnd(long amount, char* out, size_t size) {
  char digits[16];
  snprintf(digits, sizeof(digits), "%ld", amount);
  int len = strlen(digits);
  int pos = 0;
  for (int i = 0; i < len && pos < (int)size - 5; i++) {
    out[pos++] = digits[i];
    int remaining = len - i - 1;
    if (remaining > 0 && remaining % 3 == 0) out[pos++] = ',';
  }
  snprintf(out + pos, size - pos, " VND");
}

// Kiểm tra điểm chạm có nằm trong hình chữ nhật cho trước không
static bool isInside(uint16_t x, uint16_t y, int rx, int ry, int rw, int rh) {
  return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh;
}

// Nạp danh sách ngăn mới, giới hạn theo số ngăn tối đa, bỏ đánh dấu và quay về trang đầu
void FaceSelectScreen::setItems(const FaceSelectItem* newItems, int count) {
  itemCount = min(count, FACE_SELECT_MAX_ITEMS);
  for (int i = 0; i < itemCount; i++) items[i] = newItems[i];
  page = 0;
  lastShownSec = -1;
  selectedIndex = -1;
}

// Tổng số trang, tối thiểu là một trang
int FaceSelectScreen::pageCount() const {
  return max(1, (itemCount + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);
}

// Vẽ toàn bộ màn hình gồm tiêu đề, các dòng ngăn của trang hiện tại và thanh nút
void FaceSelectScreen::draw(TFT_eSPI& tft, unsigned long remainingMs) {
  tft.fillScreen(COLOR_BG);
  tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_BG);
  tft.drawString("CHOOSE A BOX", 10, 8, 2);
  tft.drawFastHLine(0, 31, 320, COLOR_BORDER);

  int first = page * ROWS_PER_PAGE;
  for (int index = first; index < first + ROWS_PER_PAGE && index < itemCount; index++) {
    drawRow(tft, index);
  }

  drawFooter(tft);
  lastShownSec = -1;
  drawCountdown(tft, remainingMs);
}

// Vẽ một dòng ngăn: số ngăn bên trái, FREE màu xanh hoặc số tiền màu cam bên phải; dòng đang đánh dấu có nền sáng và viền nhấn dày
void FaceSelectScreen::drawRow(TFT_eSPI& tft, int index) {
  int slot = index - page * ROWS_PER_PAGE;
  if (slot < 0 || slot >= ROWS_PER_PAGE) return;

  const FaceSelectItem& item = items[index];
  bool isSelected = index == selectedIndex;
  uint16_t fill = isSelected ? COLOR_SURFACE_LIGHT : COLOR_SURFACE;
  int y = ROW_TOP + slot * (ROW_H + ROW_GAP);

  tft.fillRoundRect(ROW_X, y, ROW_W, ROW_H, 6, fill);
  if (isSelected) {
    tft.drawRoundRect(ROW_X, y, ROW_W, ROW_H, 6, COLOR_ACCENT);
    tft.drawRoundRect(ROW_X + 1, y + 1, ROW_W - 2, ROW_H - 2, 5, COLOR_ACCENT);
    tft.drawRoundRect(ROW_X + 2, y + 2, ROW_W - 4, ROW_H - 4, 4, COLOR_ACCENT);
  } else {
    tft.drawRoundRect(ROW_X, y, ROW_W, ROW_H, 6, COLOR_BORDER);
  }

  char boxLabel[16];
  snprintf(boxLabel, sizeof(boxLabel), "BOX #%02d", item.boxNumber);
  tft.setTextColor(isSelected ? COLOR_TEXT_ACCENT : COLOR_TEXT_PRIMARY, fill);
  tft.drawString(boxLabel, ROW_X + 12, y + 10, 2);

  char feeLabel[24];
  if (item.feeDue > 0) {
    formatVnd(item.feeDue, feeLabel, sizeof(feeLabel));
    tft.setTextColor(COLOR_WARNING, fill);
  } else {
    snprintf(feeLabel, sizeof(feeLabel), "FREE");
    tft.setTextColor(COLOR_SUCCESS, fill);
  }
  tft.drawRightString(feeLabel, ROW_X + ROW_W - 12, y + 10, 2);
}

// Vẽ nút hủy, cặp nút chuyển trang khi danh sách dài hơn một trang và nút xác nhận
void FaceSelectScreen::drawFooter(TFT_eSPI& tft) {
  tft.fillRoundRect(CANCEL_X, FOOTER_Y, CANCEL_W, FOOTER_H, 4, COLOR_SURFACE_LIGHT);
  tft.drawRoundRect(CANCEL_X, FOOTER_Y, CANCEL_W, FOOTER_H, 4, COLOR_DANGER);
  tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_SURFACE_LIGHT);
  tft.drawCentreString("CANCEL", CANCEL_X + CANCEL_W / 2, FOOTER_Y + 7, 2);

  if (pageCount() > 1) {
    const int btnXs[2] = {PREV_X, NEXT_X};
    const char* labels[2] = {"<", ">"};
    for (int i = 0; i < 2; i++) {
      tft.fillRoundRect(btnXs[i], FOOTER_Y, PAGE_BTN_W, FOOTER_H, 4, COLOR_SURFACE_LIGHT);
      tft.drawRoundRect(btnXs[i], FOOTER_Y, PAGE_BTN_W, FOOTER_H, 4, COLOR_BORDER);
      tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_SURFACE_LIGHT);
      tft.drawCentreString(labels[i], btnXs[i] + PAGE_BTN_W / 2, FOOTER_Y + 7, 2);
    }

    // Số trang đặt cạnh tiêu đề vì thanh dưới không còn chỗ
    char pageLabel[12];
    snprintf(pageLabel, sizeof(pageLabel), "Page %d/%d", page + 1, pageCount());
    tft.fillRect(150, 4, 96, 24, COLOR_BG);
    tft.setTextColor(COLOR_TEXT_MUTED, COLOR_BG);
    tft.drawCentreString(pageLabel, 196, 8, 2);
  }

  drawConfirmButton(tft);
}

// Vẽ nút xác nhận: nền xanh khi đã đánh dấu một ngăn, chữ mờ và viền xám khi chưa chọn
void FaceSelectScreen::drawConfirmButton(TFT_eSPI& tft) {
  bool isEnabled = selectedIndex >= 0;
  uint16_t fill = isEnabled ? COLOR_SUCCESS : COLOR_SURFACE;
  tft.fillRoundRect(CONFIRM_X, FOOTER_Y, CONFIRM_W, FOOTER_H, 4, fill);
  tft.drawRoundRect(CONFIRM_X, FOOTER_Y, CONFIRM_W, FOOTER_H, 4, isEnabled ? COLOR_SUCCESS : COLOR_BORDER);
  tft.setTextColor(isEnabled ? COLOR_TEXT_ON_ACCENT : COLOR_TEXT_MUTED, fill);
  tft.drawCentreString("CONFIRM", CONFIRM_X + CONFIRM_W / 2, FOOTER_Y + 7, 2);
}

// Đánh dấu ngăn mới, vẽ lại dòng cũ và dòng mới cùng nút xác nhận
void FaceSelectScreen::selectItem(TFT_eSPI& tft, int index) {
  if (index == selectedIndex) return;
  int previous = selectedIndex;
  selectedIndex = index;
  if (previous >= 0) drawRow(tft, previous);
  drawRow(tft, selectedIndex);
  drawConfirmButton(tft);
}

// Vẽ lại số giây còn lại ở góc phải tiêu đề khi số giây thay đổi để tránh nháy màn hình
void FaceSelectScreen::drawCountdown(TFT_eSPI& tft, unsigned long remainingMs) {
  int seconds = (int)((remainingMs + 999) / 1000);
  if (seconds == lastShownSec) return;
  lastShownSec = seconds;

  char label[8];
  snprintf(label, sizeof(label), "%ds", seconds);
  tft.fillRect(250, 4, 66, 24, COLOR_BG);
  tft.setTextColor(seconds <= 10 ? COLOR_WARNING : COLOR_TEXT_MUTED, COLOR_BG);
  tft.drawRightString(label, 310, 8, 2);
}

// Vẽ thông báo đang mở ngăn đã chọn trong lúc chờ máy chủ xác nhận
void FaceSelectScreen::drawWaiting(TFT_eSPI& tft, int boxNumber) {
  tft.fillScreen(COLOR_BG);
  char label[24];
  snprintf(label, sizeof(label), "OPENING BOX #%02d", boxNumber);
  tft.setTextColor(COLOR_TEXT_PRIMARY, COLOR_BG);
  tft.drawCentreString(label, 160, 100, 4);
  tft.setTextColor(COLOR_TEXT_MUTED, COLOR_BG);
  tft.drawCentreString("Please wait a moment", 160, 140, 2);
}

// Xử lý chạm: hủy, chuyển trang, xác nhận ngăn đã đánh dấu hoặc đánh dấu một dòng ngăn của trang hiện tại
FaceSelectAction FaceSelectScreen::handleTouch(TFT_eSPI& tft, uint16_t x, uint16_t y, unsigned long remainingMs, int& pickedIndex) {
  if (isInside(x, y, CANCEL_X, FOOTER_Y, CANCEL_W, FOOTER_H)) return FACE_SELECT_CANCEL;

  if (isInside(x, y, CONFIRM_X, FOOTER_Y, CONFIRM_W, FOOTER_H)) {
    if (selectedIndex < 0) return FACE_SELECT_NONE;
    pickedIndex = selectedIndex;
    return FACE_SELECT_PICK;
  }

  if (pageCount() > 1) {
    if (isInside(x, y, PREV_X, FOOTER_Y, PAGE_BTN_W, FOOTER_H) && page > 0) {
      page--;
      draw(tft, remainingMs);
      return FACE_SELECT_NONE;
    }
    if (isInside(x, y, NEXT_X, FOOTER_Y, PAGE_BTN_W, FOOTER_H) && page < pageCount() - 1) {
      page++;
      draw(tft, remainingMs);
      return FACE_SELECT_NONE;
    }
  }

  for (int slot = 0; slot < ROWS_PER_PAGE; slot++) {
    int index = page * ROWS_PER_PAGE + slot;
    if (index >= itemCount) break;
    int rowY = ROW_TOP + slot * (ROW_H + ROW_GAP);
    if (isInside(x, y, ROW_X, rowY, ROW_W, ROW_H)) {
      selectItem(tft, index);
      return FACE_SELECT_NONE;
    }
  }
  return FACE_SELECT_NONE;
}
