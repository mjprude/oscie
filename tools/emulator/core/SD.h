// The built-in SD slot, as a folder on the Mac (host::sdRoot()).
#pragma once

#include <memory>
#include <string>

#include "Arduino.h"

#define BUILTIN_SDCARD 254
#define FILE_READ 0
#define FILE_WRITE 1
#define FILE_WRITE_BEGIN 2

class File : public Stream
{
public:
  File() {}
  explicit operator bool() const { return impl_ != nullptr; }
  int available() override;
  int read() override;
  int peek() override;
  size_t write(uint8_t b) override;
  size_t write(const uint8_t *buffer, size_t size) override;
  using Print::write;
  void flush() override;
  void close();
  const char *name() const;
  bool isDirectory() const;
  uint64_t size() const;
  File openNextFile(uint8_t mode = FILE_READ);
  void rewindDirectory();

  struct Impl;

private:
  explicit File(std::shared_ptr<Impl> impl) : impl_(std::move(impl)) {}
  std::shared_ptr<Impl> impl_;
  friend class SDClass;
};

class SDClass
{
public:
  bool begin(uint8_t csPin = BUILTIN_SDCARD);
  File open(const char *path, uint8_t mode = FILE_READ);
  bool exists(const char *path);
  bool mkdir(const char *path);
  bool remove(const char *path);
  bool rename(const char *from, const char *to);
  bool rmdir(const char *path);
};

extern SDClass SD;
