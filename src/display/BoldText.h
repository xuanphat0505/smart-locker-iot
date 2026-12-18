#pragma once
#include <TFT_eSPI.h>

// Vẽ chuỗi căn giữa với nét chữ dày hơn bằng cách vẽ chồng thêm một lần lệch sang phải 1px
void drawBoldCentreString(TFT_eSPI &tft, const char *text, int x, int y, uint8_t font);

// Vẽ chuỗi căn trái với nét chữ dày hơn bằng cách vẽ chồng thêm một lần lệch sang phải 1px
void drawBoldString(TFT_eSPI &tft, const char *text, int x, int y, uint8_t font);
