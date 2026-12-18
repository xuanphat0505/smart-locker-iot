#include "BoldText.h"

// Vẽ lần đầu kèm màu nền để xóa vùng chữ cũ, lần hai lệch 1px với nền trong suốt để không xóa mất nét của lần đầu, sau đó khôi phục màu chữ ban đầu
static void drawBoldPass(TFT_eSPI &tft, const char *text, int x, int y, uint8_t font, bool centre)
{
  const uint32_t fg = tft.textcolor;
  const uint32_t bg = tft.textbgcolor;

  if (centre)
    tft.drawCentreString(text, x, y, font);
  else
    tft.drawString(text, x, y, font);

  tft.setTextColor(fg);
  if (centre)
    tft.drawCentreString(text, x + 1, y, font);
  else
    tft.drawString(text, x + 1, y, font);

  tft.setTextColor(fg, bg);
}

// Vẽ chuỗi căn giữa với nét chữ dày hơn
void drawBoldCentreString(TFT_eSPI &tft, const char *text, int x, int y, uint8_t font)
{
  drawBoldPass(tft, text, x, y, font, true);
}

// Vẽ chuỗi căn trái với nét chữ dày hơn
void drawBoldString(TFT_eSPI &tft, const char *text, int x, int y, uint8_t font)
{
  drawBoldPass(tft, text, x, y, font, false);
}
