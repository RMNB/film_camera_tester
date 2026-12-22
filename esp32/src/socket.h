/*

    Header file for managing Device connected to a Socket
    Device detection is using ID resistors.

    Cannot use boundaries array, becase devices can be registered out of order
    or mixed between sockets.
    Instead, should check if Reading is near adc_value +/- SOCKET_DEVICE_BOUNDARIES


    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _SOCKET_H
#define _SOCKET_H

#include <Arduino.h>
#include "config.h"
#include "device.h"

#define SOCKET_DEVICE_BOUNDARIES 100
#define SOCKET_DEBOUNCE_DELAY 200

constexpr int NOT_CONNECTED = -1;

enum class SocketID : uint8_t
{
    A,
    B,
    LIGHT_UNIT
};

class Socket
{

public:
    const SocketID id;

    Socket(SocketID id, uint8_t id_pin) : id(id), id_pin(id_pin), _device(nullptr), _num_of_devices(0) {
        for (int i = 0; i < DEVICE_MAX_PINS; i++) {
            _pins[i] = NOT_IN_USE;
        }
        for (int i = 0; i < MAX_DEVICES_PER_SOCKET; i++) {
            _devices[i] = nullptr;
        }
    };

    void init()
    {
        // Analog inputs have pullup resistor (except Nano's A6 and A7),
        // but those vary from board to board
        // so better to rely on external 10K pullup resistor
        pinMode(id_pin, INPUT); // Use external pull-ups
        reset_pins();
    }

    void register_pins(uint8_t pin1, uint8_t pin2, uint8_t pin3)
    {
        _pins[0] = pin1;
        _pins[1] = pin2;
        _pins[2] = pin3;
    }

    void register_device(Device *p_device)
    {
        if (_num_of_devices < MAX_DEVICES_PER_SOCKET) {
            _devices[_num_of_devices++] = p_device;
        }
    }

    void detect()
    {
        int new_device = get_device();
        set_device(new_device);
    }

    void update()
    {
        _this_update_time = millis();
        if (_this_update_time - _last_check_time < 100) return;
        _last_check_time = _this_update_time;

        int new_device = get_device();

        if (new_device != connected_device)
        {
            if (debounce(new_device))
            {
                set_device(new_device);
            }
        }
        else
        {
            _last_update_device = connected_device;
        }
    }

    boolean connected()
    {
        return (_device != nullptr);
    }

    DeviceID device_id()
    {
        return (connected()) ? _device->id : DeviceID::NONE;
    }

    int last_adc() const
    {
        return _last_adc_value;
    }

    uint8_t pin(uint8_t i)
    {
        return _pins[i];
    }

    void setPin(uint8_t i, uint8_t value)
    {
        if (_device != nullptr && _device->pins[i] == OUTPUT)
        {
            digitalWrite(_pins[i], value);
        }
    }

    virtual void set_pins()
    {
        if (_device == nullptr) return;
        for (uint8_t i = 0; i < DEVICE_MAX_PINS; i++)
        {
            if (_device->pins[i] == NOT_IN_USE)
            {
                reset_pin(_pins[i]);
            }
            else
            {
                pinMode(_pins[i], _device->pins[i]);
                if (_device->pins[i] == OUTPUT)
                {
                    digitalWrite(_pins[i], LOW);
                }
            }
        }
    }

protected:
    const uint8_t id_pin;
    uint8_t _pins[DEVICE_MAX_PINS];
    int _last_adc_value = 0;

    Device *_device = nullptr;
    static constexpr uint8_t MAX_DEVICES_PER_SOCKET = 8;
    Device *_devices[MAX_DEVICES_PER_SOCKET];
    uint8_t _num_of_devices = 0;

    int connected_device = NOT_CONNECTED;

    unsigned long _last_update_time = 0;
    unsigned long _this_update_time = 0;
    unsigned long _last_check_time = 0;
    int _last_update_device = NOT_CONNECTED;

    void reset_pins()
    {
        for (uint8_t i = 0; i < DEVICE_MAX_PINS; i++)
        {
            reset_pin(_pins[i]);
        }
    }

    void reset_pin(uint8_t pin)
    {
        if (pin == NOT_IN_USE)
        {
            return;
        }
        else
        {
            pinMode(pin, INPUT); // Use external pull-ups/downs, pins 34, 36, 39 are input-only
        }
    }

    void set_device(int new_device)
    {
        connected_device = new_device;

        if (connected_device == NOT_CONNECTED)
        {
            _device = nullptr;
            reset_pins();
        }
        else
        {
            _device = _devices[connected_device];
            set_pins();
        }
    }

    int get_device()
    {
        int value = (analogRead(id_pin) + analogRead(id_pin) + analogRead(id_pin) + analogRead(id_pin)) >> 2;
        _last_adc_value = value;
        for (int i = 0; i < _num_of_devices; i++)
        {
            if (_devices[i] && _devices[i]->adc_value > (value - SOCKET_DEVICE_BOUNDARIES) && _devices[i]->adc_value < (value + SOCKET_DEVICE_BOUNDARIES))
                return i;
        }
        return NOT_CONNECTED;
    }

    boolean debounce(int new_device)
    {
        if (new_device != _last_update_device)
        {
            _last_update_time = _this_update_time;
        }
        _last_update_device = new_device;
        return (_this_update_time - _last_update_time > SOCKET_DEBOUNCE_DELAY);
    }
};

#endif
