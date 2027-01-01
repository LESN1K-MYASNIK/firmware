#include "core/bus_HAL.h"
#include "core/powerSave.h"
#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/buttons.h"

#define SEL_BTN 0
#define BTN_ACT LOW
#define DW_BTN 40
#define L_BTN 39
#define R_BTN 38
#define UP_BTN 41

static DeviceButtons buttonsCfg() { return DeviceButtons{L_BTN, R_BTN, UP_BTN, DW_BTN, SEL_BTN}; }

void _setup_gpio() {
    // Примусове апаратне скидання дисплея перед ініціалізацією
    pinMode(TFT_CS, OUTPUT);
    digitalWrite(TFT_CS, HIGH);
    pinMode(TFT_RST, OUTPUT);
    digitalWrite(TFT_RST, HIGH);
    delay(20);
    digitalWrite(TFT_RST, LOW);
    delay(50);
    digitalWrite(TFT_RST, HIGH);
    delay(150);

    bruceConfigPins.rotation = 3;

    // CC1101 та NRF24 на спільній шині SPI (sck=13, miso=11, mosi=12) та спільному CE/GDO0=9
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)13, (gpio_num_t)11, (gpio_num_t)12, (gpio_num_t)46, (gpio_num_t)9, (gpio_num_t)-1
    };
    bruceConfigPins.NRF24_bus = {
        (gpio_num_t)13, (gpio_num_t)11, (gpio_num_t)12, (gpio_num_t)14, (gpio_num_t)9
    };

    hal_buttons_init(buttonsCfg(), 5);

    pinMode(bruceConfigPins.CC1101_bus.cs, OUTPUT);
    pinMode(bruceConfigPins.NRF24_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.CC1101_bus.cs, HIGH);
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);

    bruceConfigPins.rfModule = CC1101_SPI_MODULE;
}

void _post_setup_gpio() {
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);
    hal_bright_attach(TFT_BL);
    hal_bright_set(TFT_BL, 100);
}

bool isCharging() { return false; }

int getBattery() { return 100; }

void _setBrightness(uint8_t brightval) { hal_bright_set(TFT_BL, brightval); }

void InputHandler(void) { hal_buttons_poll_5(buttonsCfg()); }

void powerOff() {
    esp_sleep_enable_ext0_wakeup((gpio_num_t)SEL_BTN, BTN_ACT);
    esp_deep_sleep_start();
}

void checkReboot() {
    int countDown = 0;
    if (digitalRead(L_BTN) == BTN_ACT && digitalRead(R_BTN) == BTN_ACT) {
        uint32_t time_count = millis();
        while (digitalRead(L_BTN) == BTN_ACT && digitalRead(R_BTN) == BTN_ACT) {
            if (millis() - time_count > 500) {
                if (countDown == 0) {
                    int textWidth = tft.textWidth("PWR OFF IN 3/3", 1);
                    tft.fillRect(tftWidth / 2 - textWidth / 2, 7, textWidth, 18, bruceConfig.bgColor);
                }
                tft.setTextSize(1);
                tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
                countDown = (millis() - time_count) / 1000 + 1;
                if (countDown < 4)
                    tft.drawCentreString("PWR OFF IN " + String(countDown) + "/3", tftWidth / 2, 12, 1);
                else {
                    tft.fillScreen(bruceConfig.bgColor);
                    while (digitalRead(L_BTN) == BTN_ACT || digitalRead(R_BTN) == BTN_ACT);
                    delay(200);
                    powerOff();
                }
                delay(10);
            }
        }
        delay(30);
        if (millis() - time_count > 500) {
            tft.fillRect(60, 12, tftWidth - 60, tft.fontHeight(1), bruceConfig.bgColor);
            drawStatusBar();
        }
    }
}
