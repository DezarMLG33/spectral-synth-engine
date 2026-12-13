#pragma once

// Minimal JUCE compatibility shim for Vital's DSP synthesis core
// Allows compiling Vital's headless synthesis engine without the full JUCE framework.

#include <algorithm>
#include <atomic>
#include <cassert>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <complex>
#include <functional>
#include <mutex>

// Make std namespace available in vital namespace context
namespace vital {
using std::string;
using std::vector;
using std::map;
using std::set;
using std::complex;
using std::unique_ptr;
using std::make_unique;
using std::move;
using std::to_string;
using std::sort;
using std::min;
using std::max;
using std::abs;
using std::size_t;
using std::int64_t;
using std::uint64_t;
using std::int32_t;
using std::uint32_t;
using std::int16_t;
using std::uint16_t;
using std::int8_t;
using std::uint8_t;
}

#define JUCE_LEAK_DETECTOR(ClassName)
#define JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClassName) \
    ClassName(const ClassName&) = delete;                       \
    ClassName& operator=(const ClassName&) = delete;

struct FloatVectorOperations {
  static void disableDenormalisedNumberSupport() {}
  static void enableDenormalisedNumberSupport() {}
};

class String {
public:
  String() = default;
  String(const char* s) : s_(s ? s : "") {}
  String(const std::string& s) : s_(s) {}
  String(char c) : s_(1, c) {}
  String(int v) : s_(std::to_string(v)) {}
  String(float v) : s_(std::to_string(v)) {}
  String(double v) : s_(std::to_string(v)) {}

  std::string toStdString() const { return s_; }
  const char* toRawUTF8() const { return s_.c_str(); }
  bool isEmpty() const { return s_.empty(); }
  bool isNotEmpty() const { return !s_.empty(); }
  int length() const { return static_cast<int>(s_.length()); }

  String operator+(const String& other) const { return String(s_ + other.s_); }
  String operator+(const char* other) const { return String(s_ + (other ? other : "")); }
  String& operator+=(const String& other) { s_ += other.s_; return *this; }
  bool operator==(const String& other) const { return s_ == other.s_; }
  bool operator!=(const String& other) const { return s_ != other.s_; }

  String toLowerCase() const {
    std::string r = s_;
    std::transform(r.begin(), r.end(), r.begin(), ::tolower);
    return String(r);
  }

  String trim() const {
    size_t start = s_.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return String("");
    size_t end = s_.find_last_not_of(" \t\r\n");
    return String(s_.substr(start, end - start + 1));
  }

  String fromLastOccurrenceOf(const String& sub, bool includeTarget, bool ignoreCase) const {
    size_t pos = s_.rfind(sub.s_);
    if (pos == std::string::npos) return *this;
    return String(includeTarget ? s_.substr(pos) : s_.substr(pos + sub.s_.length()));
  }

  String upToLastOccurrenceOf(const String& sub, bool includeTarget, bool ignoreCase) const {
    size_t pos = s_.rfind(sub.s_);
    if (pos == std::string::npos) return *this;
    return String(includeTarget ? s_.substr(0, pos + sub.s_.length()) : s_.substr(0, pos));
  }

  String upToFirstOccurrenceOf(const String& sub, bool includeTarget, bool ignoreCase) const {
    size_t pos = s_.find(sub.s_);
    if (pos == std::string::npos) return *this;
    return String(includeTarget ? s_.substr(0, pos + sub.s_.length()) : s_.substr(0, pos));
  }

  String substring(int start, int end) const {
    if (start >= (int)s_.length()) return String("");
    int count = (end < 0) ? -1 : (end - start);
    return String(s_.substr(start, count));
  }

  String substring(int start) const {
    if (start >= (int)s_.length()) return String("");
    return String(s_.substr(start));
  }

private:
  std::string s_;
};

inline String operator+(const char* a, const String& b) {
  return String(std::string(a ? a : "") + b.toStdString());
}

class MemoryOutputStream {
public:
  MemoryOutputStream(size_t initialSize = 0) { data_.reserve(initialSize); }
  void write(const void* src, size_t size) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(src);
    data_.insert(data_.end(), p, p + size);
  }
  const void* getData() const { return data_.data(); }
  size_t getDataSize() const { return data_.size(); }
private:
  std::vector<uint8_t> data_;
};

class Base64 {
public:
  static String toBase64(const void* src, size_t size) {
    static const char table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    const uint8_t* data = reinterpret_cast<const uint8_t*>(src);
    std::string out;
    out.reserve(((size + 2) / 3) * 4);
    for (size_t i = 0; i < size; i += 3) {
      uint32_t val = (data[i] << 16);
      if (i + 1 < size) val |= (data[i + 1] << 8);
      if (i + 2 < size) val |= data[i + 2];
      out.push_back(table[(val >> 18) & 0x3F]);
      out.push_back(table[(val >> 12) & 0x3F]);
      out.push_back((i + 1 < size) ? table[(val >> 6) & 0x3F] : '=');
      out.push_back((i + 2 < size) ? table[val & 0x3F] : '=');
    }
    return String(out);
  }

  static bool convertFromBase64(MemoryOutputStream& out, const std::string& input) {
    static const int8_t decode_table[256] = {
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,-1,-1,-1,63,
      52,53,54,55,56,57,58,59,60,61,-1,-1,-1,-1,-1,-1,
      -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,
      15,16,17,18,19,20,21,22,23,24,25,-1,-1,-1,-1,-1,
      -1,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,
      41,42,43,44,45,46,47,48,49,50,51,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1
    };

    uint32_t val = 0;
    int valb = -8;
    for (unsigned char c : input) {
      if (c == '=') break;
      int8_t d = decode_table[c];
      if (d == -1) continue;
      val = (val << 6) | d;
      valb += 6;
      if (valb >= 0) {
        uint8_t byte = static_cast<uint8_t>((val >> valb) & 0xFF);
        out.write(&byte, 1);
        valb -= 8;
      }
    }
    return true;
  }
};

// JUCE's CriticalSection and ScopedLock shim
class CriticalSection {
public:
  void enter() { mutex_.lock(); }
  void exit() { mutex_.unlock(); }
  bool tryEnter() { return mutex_.try_lock(); }
private:
  std::mutex mutex_;
};

class ScopedLock {
public:
  ScopedLock(CriticalSection& cs) : cs_(cs) { cs_.enter(); }
  ~ScopedLock() { cs_.exit(); }
private:
  CriticalSection& cs_;
};

// JUCE's File shim (minimal)
class File {
public:
  File() = default;
  File(const String& path) : path_(path.toStdString()) {}
  
  bool exists() const { return false; }
  bool hasWriteAccess() const { return true; }
  File getParentDirectory() const { return File(""); }
  bool createDirectory() const { return true; }
  String getFileNameWithoutExtension() const { return String("preset"); }
  File getChildFile(const String& name) const { return File(""); }
  String loadFileAsString() const { return String("{}"); }
  bool replaceWithText(const String& text) const { return true; }
  void deleteFile() const {}
  class OutputStream* createOutputStream() const { return nullptr; }
  String getFullPathName() const { return path_; }
  String toLowerCase() const { return String(""); }
  int compareNatural(const String& other) const { return 0; }
  
private:
  std::string path_;
};

class FileOutputStream {
public:
  FileOutputStream(const File&) {}
  ~FileOutputStream() {}
  void flush() {}
};

class StringPairArray {};

class AudioFormatWriter {
public:
  virtual ~AudioFormatWriter() {}
  virtual bool writeFromFloatArrays(float**, int, int) { return true; }
  virtual void flush() {}
};

class WavAudioFormat {
public:
  AudioFormatWriter* createWriterFor(FileOutputStream*, int, int, int, const StringPairArray&, int) { return nullptr; }
};

class PNGImageFormat {
public:
  void writeImageToStream(class Image&, FileOutputStream&) {}
};

class Image {
public:
  enum Format { RGB };
  Image(Format, int, int, bool) {}
};

class Graphics {
public:
  Graphics(Image&) {}
  void fillAll(int) {}
};

class Colour {
public:
  Colour(int) {}
};

class Path {
public:
  void startNewSubPath(float, float) {}
  void lineTo(float, float) {}
};

class PathStrokeType {
public:
  enum JointStyle { curved };
  enum EndCapStyle { rounded };
  PathStrokeType(float, JointStyle, EndCapStyle) {}
};

class MidiMessage {};

class MidiKeyboardState {};

class MidiBuffer {};

class MidiMessageMetadata {
public:
  int samplePosition = 0;
  MidiMessage getMessage() const { return MidiMessage(); }
};
