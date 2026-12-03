#include "LogBuffer.h"

LogBuffer Logger;

// Scrivono sia il loop sia il task Bluetooth: il buffer e' protetto
// da uno spinlock (dentro c'e' solo una copia di byte, niente allocazioni).
static portMUX_TYPE g_logMux = portMUX_INITIALIZER_UNLOCKED;

size_t LogBuffer::write(uint8_t c)
{
    return write(&c, 1);
}

size_t LogBuffer::write(const uint8_t *buffer, size_t size)
{
    store(buffer, size);
    return Serial.write(buffer, size);
}

void LogBuffer::store(const uint8_t *buffer, size_t size)
{
    taskENTER_CRITICAL(&g_logMux);

    for (size_t i = 0; i < size; i++)
    {
        _ring[_head] = (char)buffer[i];
        _head++;

        if (_head >= SIZE)
        {
            _head = 0;
            _wrapped = true;
        }
    }

    taskEXIT_CRITICAL(&g_logMux);
}

String LogBuffer::snapshot()
{
    // Copia sotto lock in un buffer statico, poi la String fuori dal lock.
    // Chiamata solo dal loop (web UI), quindi lo static non e' conteso.
    static char copy[SIZE + 1];
    size_t length = 0;

    taskENTER_CRITICAL(&g_logMux);

    if (_wrapped)
    {
        memcpy(copy, _ring + _head, SIZE - _head);
        memcpy(copy + (SIZE - _head), _ring, _head);
        length = SIZE;
    }
    else
    {
        memcpy(copy, _ring, _head);
        length = _head;
    }

    taskEXIT_CRITICAL(&g_logMux);

    copy[length] = '\0';

    // Se il buffer ha fatto il giro, la prima riga e' tagliata: si salta.
    const char *start = copy;
    if (_wrapped)
    {
        const char *newline = strchr(copy, '\n');
        if (newline != nullptr)
            start = newline + 1;
    }

    return String(start);
}
