// Arduino minimo per compilare i test sul computer (pio test -e native).
// Contiene solo cio' che serve a FCInterface, CameraBridge e LogBuffer.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <deque>
#include <sstream>
#include <string>
#include <vector>

#define F(x) (x)
#define SERIAL_8N1 0
#define HEX 16
#define DEC 10

template <typename A, typename B>
inline A min(A a, B b) { return (b < a) ? (A)b : a; }

// Tempo controllato dal test
extern unsigned long g_fakeMillis;
inline unsigned long millis() { return g_fakeMillis; }
inline void delay(unsigned long ms) { g_fakeMillis += ms; }

class String : public std::string
{
public:
    String() {}
    String(const char *s) : std::string(s ? s : "") {}
    String(const std::string &s) : std::string(s) {}
    template <typename T>
    String(T v) : std::string(std::to_string(v)) {}
    unsigned int length() const { return (unsigned int)size(); }
    String &operator+=(const char *s) { append(s); return *this; }
    String &operator+=(const String &s) { append(s); return *this; }
    String &operator+=(char c) { push_back(c); return *this; }
    friend String operator+(const String &a, const String &b) { return String(std::string(a) + std::string(b)); }
    friend String operator+(const String &a, const char *b) { return String(std::string(a) + b); }
    friend String operator+(const char *a, const String &b) { return String(a + std::string(b)); }
};

// Print: Logger.print / println / printf finiscono in un buffer.
class Print
{
public:
    virtual ~Print() {}
    virtual size_t write(uint8_t c) = 0;
    virtual size_t write(const uint8_t *buffer, size_t size)
    {
        for (size_t i = 0; i < size; i++) write(buffer[i]);
        return size;
    }
    size_t print(const char *s) { return write((const uint8_t *)s, strlen(s)); }
    size_t print(const String &s) { return print(s.c_str()); }
    size_t print(char c) { return write((uint8_t)c); }
    template <typename T>
    size_t print(T v, int base = DEC)
    {
        std::ostringstream o;
        if (base == HEX) o << std::hex;
        o << +v;
        return print(o.str().c_str());
    }
    size_t println() { return print("\n"); }
    template <typename T>
    size_t println(T v) { size_t n = print(v); return n + println(); }
    template <typename T>
    size_t println(T v, int base) { size_t n = print(v, base); return n + println(); }
    size_t printf(const char *fmt, ...)
    {
        char buf[256];
        va_list ap;
        va_start(ap, fmt);
        int n = vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        return print(buf), (size_t)n;
    }
};

class FakeSerial : public Print
{
public:
    std::deque<uint8_t> rx;          // byte che "arrivano" dall'FC
    std::vector<uint8_t> tx;         // byte inviati all'FC
    void begin(unsigned long, int = 0, int = -1, int = -1) {}
    int available() { return (int)rx.size(); }
    int read() { if (rx.empty()) return -1; uint8_t c = rx.front(); rx.pop_front(); return c; }
    void flush() {}
    using Print::write;
    size_t write(uint8_t c) override { tx.push_back(c); return 1; }
};

extern FakeSerial Serial;
extern FakeSerial Serial1;

// FreeRTOS: un solo thread nei test, il lock non serve
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define taskENTER_CRITICAL(m) ((void)(m))
#define taskEXIT_CRITICAL(m) ((void)(m))
