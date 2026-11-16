// Arduino's Print and Stream, with Teensy's printf.
#pragma once

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>

#define DEC 10
#define HEX 16
#define OCT 8
#define BIN 2

class __FlashStringHelper;
#define F(s) (reinterpret_cast<const __FlashStringHelper *>(s))

// Only as much of String as library headers mention.
class String
{
public:
  String(const char *s = "") : s_(s ? s : "") {}
  const char *c_str() const { return s_.c_str(); }
  unsigned int length() const { return s_.length(); }

private:
  std::string s_;
};

class Print
{
public:
  virtual ~Print() {}
  virtual size_t write(uint8_t b) = 0;
  virtual size_t write(const uint8_t *buffer, size_t size)
  {
    size_t n = 0;
    while (size--)
    {
      n += write(*buffer++);
    }
    return n;
  }
  size_t write(const char *s) { return s ? write(reinterpret_cast<const uint8_t *>(s), strlen(s)) : 0; }
  size_t write(const char *buffer, size_t size) { return write(reinterpret_cast<const uint8_t *>(buffer), size); }
  virtual void flush() {}

  size_t print(const char *s) { return write(s); }
  size_t print(const String &s) { return write(s.c_str()); }
  size_t print(const __FlashStringHelper *s) { return write(reinterpret_cast<const char *>(s)); }
  size_t print(char c) { return write(static_cast<uint8_t>(c)); }
  size_t print(unsigned char n, int base = DEC) { return printNumber(n, base, false); }
  size_t print(int n, int base = DEC) { return printSigned(n, base); }
  size_t print(unsigned int n, int base = DEC) { return printNumber(n, base, false); }
  size_t print(long n, int base = DEC) { return printSigned(n, base); }
  size_t print(unsigned long n, int base = DEC) { return printNumber(n, base, false); }
  size_t print(long long n, int base = DEC) { return printSigned(n, base); }
  size_t print(unsigned long long n, int base = DEC) { return printNumber(n, base, false); }
  size_t print(double n, int digits = 2) { return printFloat(n, digits); }

  size_t println() { return write("\r\n"); }
  template <typename T>
  size_t println(const T &value)
  {
    const size_t n = print(value);
    return n + println();
  }
  template <typename T>
  size_t println(const T &value, int format)
  {
    const size_t n = print(value, format);
    return n + println();
  }

  int printf(const char *format, ...) __attribute__((format(printf, 2, 3)))
  {
    char stack[256];
    va_list args;
    va_start(args, format);
    const int len = vsnprintf(stack, sizeof(stack), format, args);
    va_end(args);
    if (len < 0)
    {
      return len;
    }
    if (static_cast<size_t>(len) < sizeof(stack))
    {
      return static_cast<int>(write(stack, len));
    }
    std::string heap(len + 1, '\0');
    va_start(args, format);
    vsnprintf(&heap[0], heap.size(), format, args);
    va_end(args);
    return static_cast<int>(write(heap.c_str(), len));
  }

private:
  size_t printSigned(long long n, int base)
  {
    if (base == DEC && n < 0)
    {
      return print('-') + printNumber(static_cast<unsigned long long>(-n), base, false);
    }
    return printNumber(static_cast<unsigned long long>(n), base, false);
  }

  size_t printNumber(unsigned long long n, int base, bool)
  {
    if (base < 2)
    {
      base = 10;
    }
    char buf[66];
    char *p = buf + sizeof(buf) - 1;
    *p = '\0';
    do
    {
      const int digit = static_cast<int>(n % base);
      *--p = static_cast<char>(digit < 10 ? '0' + digit : 'A' + digit - 10);
      n /= base;
    } while (n);
    return write(p);
  }

  size_t printFloat(double n, int digits)
  {
    char buf[64];
    snprintf(buf, sizeof(buf), "%.*f", digits, n);
    return write(buf);
  }
};

class Stream : public Print
{
public:
  virtual int available() = 0;
  virtual int read() = 0;
  virtual int peek() = 0;

  // Reads up to length bytes, stopping before terminator (which is consumed) or at the end.
  // Arduino's also gives up after a timeout; with files and the terminal there's no waiting.
  size_t readBytesUntil(char terminator, char *buffer, size_t length)
  {
    size_t n = 0;
    while (n < length)
    {
      const int c = read();
      if (c < 0 || c == terminator)
      {
        break;
      }
      buffer[n++] = static_cast<char>(c);
    }
    return n;
  }
  size_t readBytes(char *buffer, size_t length)
  {
    size_t n = 0;
    while (n < length)
    {
      const int c = read();
      if (c < 0)
      {
        break;
      }
      buffer[n++] = static_cast<char>(c);
    }
    return n;
  }
  void setTimeout(unsigned long) {}
};
