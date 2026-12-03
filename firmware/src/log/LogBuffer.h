#pragma once

#include <Arduino.h>

// Stampa sulla seriale USB come prima e tiene una copia delle ultime
// righe in RAM, per la pagina LOGS della web UI.
// Si usa come Serial: Logger.println(...), Logger.printf(...).
class LogBuffer : public Print
{
public:
    using Print::write;
    size_t write(uint8_t c) override;
    size_t write(const uint8_t *buffer, size_t size) override;

    // Copia del log (dalla riga piu' vecchia alla piu' recente).
    String snapshot();

    static constexpr size_t SIZE = 6144;

private:
    void store(const uint8_t *buffer, size_t size);

    char _ring[SIZE];
    size_t _head = 0;      // prossima posizione da scrivere
    bool _wrapped = false; // il buffer ha gia' fatto il giro
};

extern LogBuffer Logger;
