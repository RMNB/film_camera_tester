#include "async_lcd.h"
#include <string.h>

AsyncLCD::AsyncLCD(uint8_t lcd_addr, uint8_t cols, uint8_t rows)
    : _hw(lcd_addr, cols, rows),
      _cols((cols > MAX_COLS) ? MAX_COLS : cols),
      _rows((rows > MAX_ROWS) ? MAX_ROWS : rows)
{
    memset(_desired, ' ', sizeof(_desired));
    memset(_displayed, ' ', sizeof(_displayed));
}

void AsyncLCD::init()
{
    if (!_mutex)
    {
        _mutex = xSemaphoreCreateMutex();
    }

    // Initialize physical LCD once before starting background flush task
    _hw.init();

    if (_mutex && xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        memset(_desired, ' ', sizeof(_desired));
        memset(_displayed, ' ', sizeof(_displayed));
        _cur_col = 0;
        _cur_row = 0;
        _displayed_col = 0;
        _displayed_row = 0;
        _blink = false;
        _displayed_blink = false;
        _cursor = false;
        _displayed_cursor = false;
        _backlight = false;
        _displayed_backlight = false;
        _custom_char_mask = 0;
        _dirty = false;
        _desired_seq = 0;
        _flushed_seq = 0;
        xSemaphoreGive(_mutex);
    }

    if (!_task)
    {
        xTaskCreatePinnedToCore(
            taskEntry,
            "AsyncLCD",
            TASK_STACK_BYTES,
            this,
            TASK_PRIORITY,
            &_task,
            TASK_CORE);
    }
}

void AsyncLCD::notifyTask()
{
    if (_task)
    {
        xTaskNotifyGive(_task);
    }
}

void AsyncLCD::backlight()
{
    if (!_mutex) return;
    if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        _backlight = true;
        _dirty = true;
        _desired_seq++;
        xSemaphoreGive(_mutex);
        notifyTask();
    }
}

void AsyncLCD::noBacklight()
{
    if (!_mutex) return;
    if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        _backlight = false;
        _dirty = true;
        _desired_seq++;
        xSemaphoreGive(_mutex);
        notifyTask();
    }
}

void AsyncLCD::clear()
{
    if (!_mutex) return;
    if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        memset(_desired, ' ', sizeof(_desired));
        _cur_col = 0;
        _cur_row = 0;
        _dirty = true;
        _desired_seq++;
        xSemaphoreGive(_mutex);
        notifyTask();
    }
}

void AsyncLCD::home()
{
    setCursor(0, 0);
}

void AsyncLCD::setCursor(uint8_t col, uint8_t row)
{
    if (!_mutex) return;
    if (col >= _cols) col = _cols - 1;
    if (row >= _rows) row = _rows - 1;

    bool should_notify = false;
    if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        _cur_col = col;
        _cur_row = row;
        if (_blink || _cursor)
        {
            _dirty = true;
            _desired_seq++;
            should_notify = true;
        }
        xSemaphoreGive(_mutex);
    }
    if (should_notify)
    {
        notifyTask();
    }
}

void AsyncLCD::blink()
{
    if (!_mutex) return;
    if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        _blink = true;
        _dirty = true;
        _desired_seq++;
        xSemaphoreGive(_mutex);
        notifyTask();
    }
}

void AsyncLCD::noBlink()
{
    if (!_mutex) return;
    if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        _blink = false;
        _dirty = true;
        _desired_seq++;
        xSemaphoreGive(_mutex);
        notifyTask();
    }
}

void AsyncLCD::cursor()
{
    if (!_mutex) return;
    if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        _cursor = true;
        _dirty = true;
        _desired_seq++;
        xSemaphoreGive(_mutex);
        notifyTask();
    }
}

void AsyncLCD::noCursor()
{
    if (!_mutex) return;
    if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        _cursor = false;
        _dirty = true;
        _desired_seq++;
        xSemaphoreGive(_mutex);
        notifyTask();
    }
}

void AsyncLCD::createChar(uint8_t location, const uint8_t *charmap)
{
    if (!_mutex || !charmap) return;
    location &= 0x07;
    if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        memcpy(_custom_chars[location], charmap, 8);
        _custom_char_mask |= (1U << location);
        _dirty = true;
        _desired_seq++;
        xSemaphoreGive(_mutex);
        notifyTask();
    }
}

size_t AsyncLCD::write(uint8_t ch)
{
    if (!_mutex) return 0;
    if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        if (_cur_row < _rows && _cur_col < _cols)
        {
            _desired[_cur_row][_cur_col] = ch;
            _cur_col++;
            _dirty = true;
            _desired_seq++;
        }
        xSemaphoreGive(_mutex);
        notifyTask();
    }
    return 1;
}

size_t AsyncLCD::write(const uint8_t *buffer, size_t size)
{
    if (!_mutex || !buffer || size == 0) return 0;
    bool changed = false;
    if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
    {
        for (size_t i = 0; i < size; i++)
        {
            if (_cur_row < _rows && _cur_col < _cols)
            {
                _desired[_cur_row][_cur_col] = buffer[i];
                _cur_col++;
                changed = true;
            }
            else
            {
                break;
            }
        }
        if (changed)
        {
            _dirty = true;
            _desired_seq++;
        }
        xSemaphoreGive(_mutex);
        if (changed)
        {
            notifyTask();
        }
    }
    return size;
}

void AsyncLCD::flushBlocking(uint32_t timeout_ms)
{
    uint32_t target = _desired_seq;
    notifyTask();
    uint32_t start = millis();
    while ((int32_t)(_flushed_seq - target) < 0 && (millis() - start) < timeout_ms)
    {
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

void AsyncLCD::taskEntry(void *arg)
{
    AsyncLCD *self = static_cast<AsyncLCD *>(arg);
    if (self)
    {
        self->taskLoop();
    }
    vTaskDelete(nullptr);
}

void AsyncLCD::taskLoop()
{
    for (;;)
    {
        // Sleep at 0% CPU until the shadow buffer is marked dirty
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        // Short coalescing window so multi-line redraws batch into a single diff pass
        vTaskDelay(pdMS_TO_TICKS(COALESCE_MS));
        ulTaskNotifyTake(pdTRUE, 0);

        while (true)
        {
            Snapshot snap;
            bool should_flush = false;

            if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE)
            {
                if (_dirty)
                {
                    memcpy(snap.buf, _desired, sizeof(snap.buf));
                    snap.cur_col = _cur_col;
                    snap.cur_row = _cur_row;
                    snap.blink = _blink;
                    snap.cursor = _cursor;
                    snap.backlight = _backlight;
                    snap.custom_mask = _custom_char_mask;
                    if (snap.custom_mask != 0)
                    {
                        memcpy(snap.custom_chars, _custom_chars, sizeof(snap.custom_chars));
                        _custom_char_mask = 0;
                    }
                    snap.seq = _desired_seq;
                    _dirty = false;
                    should_flush = true;
                }
                xSemaphoreGive(_mutex);
            }

            if (!should_flush)
            {
                break;
            }

            applySnapshotToHardware(snap);
            _flushed_seq = snap.seq;
        }
    }
}

void AsyncLCD::applySnapshotToHardware(const Snapshot &snap)
{
    // 1. Backlight
    if (snap.backlight != _displayed_backlight)
    {
        if (snap.backlight)
        {
            _hw.backlight();
        }
        else
        {
            _hw.noBacklight();
        }
        _displayed_backlight = snap.backlight;
    }

    // 2. Upload any dirty custom glyphs to CGRAM
    bool cgram_written = false;
    if (snap.custom_mask != 0)
    {
        for (uint8_t slot = 0; slot < 8; slot++)
        {
            if (snap.custom_mask & (1U << slot))
            {
                uint8_t glyph_data[8];
                memcpy(glyph_data, snap.custom_chars[slot], 8);
                _hw.createChar(slot, glyph_data);
                cgram_written = true;
            }
        }
    }

    // 3. Check whether any character cells differ from what is currently on the LCD
    bool any_cell_changed = false;
    for (uint8_t r = 0; r < _rows && !any_cell_changed; r++)
    {
        for (uint8_t c = 0; c < _cols; c++)
        {
            if (snap.buf[r][c] != _displayed[r][c])
            {
                any_cell_changed = true;
                break;
            }
        }
    }

    // 4. Temporarily hide blink/cursor while rewriting cells to avoid cursor jumping
    bool blink_paused = false;
    bool cursor_paused = false;
    if (any_cell_changed || cgram_written)
    {
        if (_displayed_blink)
        {
            _hw.noBlink();
            _displayed_blink = false;
            blink_paused = true;
        }
        if (_displayed_cursor)
        {
            _hw.noCursor();
            _displayed_cursor = false;
            cursor_paused = true;
        }
    }

    // 5. Minimal diff-based DDRAM writes: only transmit contiguous changed spans
    bool cursor_moved_by_write = false;
    if (any_cell_changed)
    {
        for (uint8_t r = 0; r < _rows; r++)
        {
            uint8_t c = 0;
            while (c < _cols)
            {
                if (snap.buf[r][c] == _displayed[r][c])
                {
                    c++;
                    continue;
                }

                _hw.setCursor(c, r);
                cursor_moved_by_write = true;

                while (c < _cols && snap.buf[r][c] != _displayed[r][c])
                {
                    _hw.write(snap.buf[r][c]);
                    _displayed[r][c] = snap.buf[r][c];
                    c++;
                }
                _displayed_col = c;
                _displayed_row = r;
            }
        }
    }

    // 6. Sync cursor position and blink/underline state
    uint8_t target_col = (snap.cur_col < _cols) ? snap.cur_col : (_cols - 1);
    uint8_t target_row = (snap.cur_row < _rows) ? snap.cur_row : (_rows - 1);

    if (snap.blink || snap.cursor)
    {
        if (cursor_moved_by_write || cgram_written || blink_paused || cursor_paused ||
            target_col != _displayed_col || target_row != _displayed_row)
        {
            _hw.setCursor(target_col, target_row);
            _displayed_col = target_col;
            _displayed_row = target_row;
        }
    }

    if (snap.blink != _displayed_blink)
    {
        if (snap.blink) _hw.blink();
        else _hw.noBlink();
        _displayed_blink = snap.blink;
    }

    if (snap.cursor != _displayed_cursor)
    {
        if (snap.cursor) _hw.cursor();
        else _hw.noCursor();
        _displayed_cursor = snap.cursor;
    }
}
