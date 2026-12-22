/*
    AsyncLCD — Non-blocking drop-in wrapper for LiquidCrystal_I2C

    - Maintains an in-RAM 20x4 shadow framebuffer + cursor/blink/backlight/CGRAM state
    - All LCD.print/write/clear/setCursor/blink calls return in microseconds
    - Dedicated low-priority FreeRTOS task (Core 0) coalesces bursts and flushes
      only changed characters over I2C (zero flicker, zero redundant I2C traffic)
*/

#pragma once

#ifndef _ASYNC_LCD_H
#define _ASYNC_LCD_H

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <Print.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

class AsyncLCD : public Print
{
public:
    static constexpr uint8_t MAX_COLS = 20;
    static constexpr uint8_t MAX_ROWS = 4;
    static constexpr uint32_t COALESCE_MS = 8;
    static constexpr uint32_t TASK_STACK_BYTES = 3072;
    static constexpr UBaseType_t TASK_PRIORITY = 1;
    static constexpr BaseType_t TASK_CORE = 0;

    AsyncLCD(uint8_t lcd_addr, uint8_t cols = MAX_COLS, uint8_t rows = MAX_ROWS);

    void init();
    void backlight();
    void noBacklight();
    void clear();
    void home();
    void setCursor(uint8_t col, uint8_t row);
    void blink();
    void noBlink();
    void cursor();
    void noCursor();
    void createChar(uint8_t location, const uint8_t *charmap);

    size_t write(uint8_t ch) override;
    size_t write(const uint8_t *buffer, size_t size) override;
    using Print::write;

    // Optional synchronization helper (e.g., before reboot)
    void flushBlocking(uint32_t timeout_ms = 200);

private:
    struct Snapshot
    {
        uint8_t buf[MAX_ROWS][MAX_COLS];
        uint8_t cur_col;
        uint8_t cur_row;
        bool blink;
        bool cursor;
        bool backlight;
        uint8_t custom_mask;
        uint8_t custom_chars[8][8];
        uint32_t seq;
    };

    LiquidCrystal_I2C _hw;
    uint8_t _cols;
    uint8_t _rows;

    SemaphoreHandle_t _mutex = nullptr;
    TaskHandle_t _task = nullptr;

    // Shared desired state (guarded by _mutex)
    uint8_t _desired[MAX_ROWS][MAX_COLS];
    uint8_t _cur_col = 0;
    uint8_t _cur_row = 0;
    bool _blink = false;
    bool _cursor = false;
    bool _backlight = false;
    uint8_t _custom_char_mask = 0;
    uint8_t _custom_chars[8][8] = {};
    bool _dirty = false;
    std::atomic<uint32_t> _desired_seq{0};
    std::atomic<uint32_t> _flushed_seq{0};

    // Hardware-mirrored state (owned exclusively by lcd_task)
    uint8_t _displayed[MAX_ROWS][MAX_COLS];
    uint8_t _displayed_col = 0;
    uint8_t _displayed_row = 0;
    bool _displayed_blink = false;
    bool _displayed_cursor = false;
    bool _displayed_backlight = false;

    void notifyTask();
    static void taskEntry(void *arg);
    void taskLoop();
    void applySnapshotToHardware(const Snapshot &snap);
};

#endif // _ASYNC_LCD_H
