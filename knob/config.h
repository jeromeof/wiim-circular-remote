// Pins and tuning for the Elecrow CrowPanel 2.1" rotary display (from Elecrow's example code).
#pragma once
#define SCREEN_SIZE 480
#define PIN_SDA 38
#define PIN_SCL 39
#define PIN_ENC_A 42
#define PIN_ENC_B 4
#define PIN_BACKLIGHT 6
#define ADDR_EXPANDER 0x21
#define ADDR_TOUCH 0x15
#define TOUCH_Y_OFFSET 20
// Expander bits
#define EXP_TOUCH_RST 0
#define EXP_TOUCH_INT 2
#define EXP_LCD_POWER 3
#define EXP_LCD_RST 4
#define EXP_BUTTON 5

#define VOLUME_STEP 2
#define IDLE_MS 10000  // controls hide, and the home screen returns, after this
#define BRIGHTNESS 204
#define DEFAULT_CITY "Dublin, IE"
#define DEFAULT_TZ "GMT0IST,M3.5.0/1,M10.5.0"
