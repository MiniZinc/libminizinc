/* -*- mode: C++; c-basic-offset: 2; indent-tabs-mode: nil -*- */

/*
 *  Main authors:
 *     Guido Tack <guido.tack@monash.edu>
 */

/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#pragma once

#include <minizinc/exception.hh>
#include <minizinc/memory.hh>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <functional>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace MiniZinc {
class IntVal;

IntVal abs(const IntVal& x);

class FloatVal;

class IntVal {
  friend IntVal operator+(const IntVal& x, const IntVal& y);
  friend IntVal operator-(const IntVal& x, const IntVal& y);
  friend IntVal operator*(const IntVal& x, const IntVal& y);
  friend IntVal operator/(const IntVal& x, const IntVal& y);
  friend IntVal operator%(const IntVal& x, const IntVal& y);
  friend bool operator==(const IntVal& x, const IntVal& y);
  friend class FloatVal;

private:
  long long int _v;
  bool _infinity;
  IntVal(long long int v, bool infinity) : _v(v), _infinity(infinity) {}

  static long long int safePlus(long long int x, long long int y) {
    if (x < 0) {
      if (y < std::numeric_limits<long long int>::min() - x) {
        throw ArithmeticError("integer overflow");
      }
    } else {
      if (y > std::numeric_limits<long long int>::max() - x) {
        throw ArithmeticError("integer overflow");
      }
    }
    return x + y;
  }
  static long long int safeMinus(long long int x, long long int y) {
    if (x < 0) {
      if (y > x - std::numeric_limits<long long int>::min()) {
        throw ArithmeticError("integer overflow");
      }
    } else {
      if (y < x - std::numeric_limits<long long int>::max()) {
        throw ArithmeticError("integer overflow");
      }
    }
    return x - y;
  }
  static long long int safeMult(long long int x, long long int y) {
    if (y == 0) {
      return 0;
    }
    long long unsigned int x_abs = (x < 0 ? 0 - x : x);
    long long unsigned int y_abs = (y < 0 ? 0 - y : y);
    if (x_abs > std::numeric_limits<long long int>::max() / y_abs) {
      throw ArithmeticError("integer overflow");
    }
    return x * y;
  }
  static long long int safeDiv(long long int x, long long int y) {
    if (y == 0) {
      throw ArithmeticError("integer division by zero");
    }
    if (x == 0) {
      return 0;
    }
    if (x == std::numeric_limits<long long int>::min() && y == -1) {
      throw ArithmeticError("integer overflow");
    }
    return x / y;
  }
  static long long int safeMod(long long int x, long long int y) {
    if (y == 0) {
      throw ArithmeticError("integer division by zero");
    }
    if (y == -1) {
      return 0;
    }
    return x % y;
  }

public:
  IntVal() : _v(0), _infinity(false) {}
  IntVal(long long int v) : _v(v), _infinity(false) {}
  IntVal(const FloatVal& v);

  long long int toInt() const {
    if (!isFinite()) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    return _v;
  }

  bool isFinite() const { return !_infinity; }
  bool isPlusInfinity() const { return _infinity && _v == 1; }
  bool isMinusInfinity() const { return _infinity && _v == -1; }

  IntVal& operator+=(const IntVal& x) {
    if (!(isFinite() && x.isFinite())) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v = safePlus(_v, x._v);
    return *this;
  }
  IntVal& operator-=(const IntVal& x) {
    if (!(isFinite() && x.isFinite())) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v = safeMinus(_v, x._v);
    return *this;
  }
  IntVal& operator*=(const IntVal& x) {
    if (!(isFinite() && x.isFinite())) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v = safeMult(_v, x._v);
    return *this;
  }
  IntVal& operator/=(const IntVal& x) {
    if (!(isFinite() && x.isFinite())) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v = safeDiv(_v, x._v);
    return *this;
  }
  IntVal operator-() const {
    IntVal r = *this;
    r._v = safeMinus(0, _v);
    return r;
  }
  IntVal& operator++() {
    if (!isFinite()) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v = safePlus(_v, 1);
    return *this;
  }
  IntVal operator++(int) {
    if (!isFinite()) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    IntVal ret = *this;
    _v = safePlus(_v, 1);
    return ret;
  }
  IntVal& operator--() {
    if (!isFinite()) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v = safeMinus(_v, 1);
    return *this;
  }
  IntVal operator--(int) {
    if (!isFinite()) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    IntVal ret = *this;
    _v = safeMinus(_v, 1);
    return ret;
  }
  IntVal pow(const IntVal& exponent) {
    if (!exponent.isFinite() || !isFinite()) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    if (exponent == 0) {
      return 1;
    }
    if (exponent == 1) {
      return *this;
    }
    if (exponent.toInt() < 0) {
      if (*this == 0) {
        throw ArithmeticError("negative power of zero");
      }
      if (*this == 1) {
        return 1;
      }
      if (*this == -1) {
        return exponent % 2 == 0 ? 1 : -1;
      }
      return 0;
    }
    IntVal result = 1;
    for (int i = 0; i < exponent.toInt(); i++) {
      result *= *this;
    }
    return result;
  }

  static IntVal minint();
  static IntVal maxint();
  static IntVal infinity();

  /// Infinity-safe addition
  IntVal plus(int x) const {
    if (isFinite()) {
      return safePlus(_v, x);
    }
    return *this;
  }
  /// Infinity-safe subtraction
  IntVal minus(int x) const {
    if (isFinite()) {
      return safeMinus(_v, x);
    }
    return *this;
  }

  size_t hash() const {
    std::hash<long long int> longhash;
    return longhash(_v);
  }
};

inline bool operator==(const IntVal& x, const IntVal& y) {
  return x._infinity == y._infinity && x._v == y._v;
}
inline bool operator<=(const IntVal& x, const IntVal& y) {
  return y.isPlusInfinity() || x.isMinusInfinity() ||
         (x.isFinite() && y.isFinite() && x.toInt() <= y.toInt());
}
inline bool operator<(const IntVal& x, const IntVal& y) {
  return (y.isPlusInfinity() && !x.isPlusInfinity()) ||
         (x.isMinusInfinity() && !y.isMinusInfinity()) ||
         (x.isFinite() && y.isFinite() && x.toInt() < y.toInt());
}
inline bool operator>=(const IntVal& x, const IntVal& y) { return y <= x; }
inline bool operator>(const IntVal& x, const IntVal& y) { return y < x; }
inline bool operator!=(const IntVal& x, const IntVal& y) { return !(x == y); }
inline IntVal operator+(const IntVal& x, const IntVal& y) {
  if (!(x.isFinite() && y.isFinite())) {
    throw ArithmeticError("arithmetic operation on infinite value");
  }
  return IntVal::safePlus(x._v, y._v);
}
inline IntVal operator-(const IntVal& x, const IntVal& y) {
  if (!(x.isFinite() && y.isFinite())) {
    throw ArithmeticError("arithmetic operation on infinite value");
  }
  return IntVal::safeMinus(x._v, y._v);
}
inline IntVal operator*(const IntVal& x, const IntVal& y) {
  if (!x.isFinite()) {
    if (y.isFinite() && (y._v == 1 || y._v == -1)) {
      return IntVal(IntVal::safeMult(x._v, y._v), !x.isFinite());
    }
  } else if (!y.isFinite()) {
    if (x.isFinite() && (y._v == 1 || y._v == -1)) {
      return IntVal(IntVal::safeMult(x._v, y._v), true);
    }
  } else {
    return IntVal::safeMult(x._v, y._v);
  }
  throw ArithmeticError("arithmetic operation on infinite value");
}
inline IntVal operator/(const IntVal& x, const IntVal& y) {
  if (y.isFinite() && (y._v == 1 || y._v == -1)) {
    return IntVal(IntVal::safeMult(x._v, y._v), !x.isFinite());
  }
  if (!(x.isFinite() && y.isFinite())) {
    throw ArithmeticError("arithmetic operation on infinite value");
  }
  return IntVal::safeDiv(x._v, y._v);
}
inline IntVal operator%(const IntVal& x, const IntVal& y) {
  if (!(x.isFinite() && y.isFinite())) {
    throw ArithmeticError("arithmetic operation on infinite value");
  }
  return IntVal::safeMod(x._v, y._v);
}
template <class Char, class Traits>
std::basic_ostream<Char, Traits>& operator<<(std::basic_ostream<Char, Traits>& os,
                                             const IntVal& s) {
  if (s.isMinusInfinity()) {
    return os << "-infinity";
  }
  if (s.isPlusInfinity()) {
    return os << "infinity";
  }
  return os << s.toInt();
}
inline IntVal abs(const IntVal& x) {
  if (!x.isFinite()) {
    return IntVal::infinity();
  }
  return x < 0 ? -x : x;
}
}  // namespace MiniZinc

namespace std {
template <>
struct equal_to<MiniZinc::IntVal> {
public:
  bool operator()(const MiniZinc::IntVal& s0, const MiniZinc::IntVal& s1) const { return s0 == s1; }
};
}  // namespace std

namespace std {
template <>
struct hash<MiniZinc::IntVal> {
public:
  size_t operator()(const MiniZinc::IntVal& s) const { return s.hash(); }
};
}  // namespace std

namespace MiniZinc {

class FloatVal {
  friend FloatVal operator+(const FloatVal& x, const FloatVal& y);
  friend FloatVal operator-(const FloatVal& x, const FloatVal& y);
  friend FloatVal operator*(const FloatVal& x, const FloatVal& y);
  friend FloatVal operator/(const FloatVal& x, const FloatVal& y);
  friend bool operator==(const FloatVal& x, const FloatVal& y);
  friend class IntVal;

private:
  double _v;
  bool _infinity;
  void checkOverflow() const {
    if (!std::isfinite(_v)) {
      throw ArithmeticError("overflow in floating point operation");
    }
  }
  FloatVal(double v, bool infinity) : _v(v), _infinity(infinity) { checkOverflow(); }

public:
  FloatVal() : _v(0.0), _infinity(false) {}
  FloatVal(double v) : _v(v), _infinity(false) { checkOverflow(); }
  FloatVal(const IntVal& v) : _v(static_cast<double>(v._v)), _infinity(!v.isFinite()) {}

  double toDouble() const {
    if (!isFinite()) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    return _v;
  }

  bool isFinite() const { return !_infinity; }
  bool isPlusInfinity() const { return _infinity && _v == 1.0; }
  bool isMinusInfinity() const { return _infinity && _v == -1.0; }

  FloatVal& operator+=(const FloatVal& x) {
    if (!(isFinite() && x.isFinite())) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v += x._v;
    checkOverflow();
    return *this;
  }
  FloatVal& operator-=(const FloatVal& x) {
    if (!(isFinite() && x.isFinite())) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v -= x._v;
    checkOverflow();
    return *this;
  }
  FloatVal& operator*=(const FloatVal& x) {
    if (!(isFinite() && x.isFinite())) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v *= x._v;
    checkOverflow();
    return *this;
  }
  FloatVal& operator/=(const FloatVal& x) {
    if (!(isFinite() && x.isFinite())) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v = _v / x._v;
    checkOverflow();
    return *this;
  }
  FloatVal operator-() const {
    FloatVal r = *this;
    r._v = -r._v;
    return r;
  }
  FloatVal& operator++() {
    if (!isFinite()) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v = _v + 1;
    checkOverflow();
    return *this;
  }
  FloatVal operator++(int) {
    if (!isFinite()) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    FloatVal ret = *this;
    _v = _v + 1;
    checkOverflow();
    return ret;
  }
  FloatVal& operator--() {
    if (!isFinite()) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    _v = _v - 1;
    checkOverflow();
    return *this;
  }
  FloatVal operator--(int) {
    if (!isFinite()) {
      throw ArithmeticError("arithmetic operation on infinite value");
    }
    FloatVal ret = *this;
    _v = _v - 1;
    checkOverflow();
    return ret;
  }

  static FloatVal minfloat();
  static FloatVal maxfloat();
  static FloatVal infinity();

  /// Infinity-safe addition
  FloatVal plus(int x) {
    if (isFinite()) {
      return (*this) + x;
    }
    return *this;
  }
  /// Infinity-safe subtraction
  FloatVal minus(int x) {
    if (isFinite()) {
      return (*this) - x;
    }
    return *this;
  }

  size_t hash() const {
    std::hash<double> doublehash;
    return doublehash(_v);
  }
};

inline bool operator==(const FloatVal& x, const FloatVal& y) {
  return x._infinity == y._infinity && x._v == y._v;
}
inline bool operator<=(const FloatVal& x, const FloatVal& y) {
  return y.isPlusInfinity() || x.isMinusInfinity() ||
         (x.isFinite() && y.isFinite() && x.toDouble() <= y.toDouble());
}
inline bool operator<(const FloatVal& x, const FloatVal& y) {
  return (y.isPlusInfinity() && !x.isPlusInfinity()) ||
         (x.isMinusInfinity() && !y.isMinusInfinity()) ||
         (x.isFinite() && y.isFinite() && x.toDouble() < y.toDouble());
}
inline bool operator>=(const FloatVal& x, const FloatVal& y) { return y <= x; }
inline bool operator>(const FloatVal& x, const FloatVal& y) { return y < x; }
inline bool operator!=(const FloatVal& x, const FloatVal& y) { return !(x == y); }
inline FloatVal operator+(const FloatVal& x, const FloatVal& y) {
  if (!(x.isFinite() && y.isFinite())) {
    throw ArithmeticError("arithmetic operation on infinite value");
  }
  return x.toDouble() + y.toDouble();
}
inline FloatVal operator-(const FloatVal& x, const FloatVal& y) {
  if (!(x.isFinite() && y.isFinite())) {
    throw ArithmeticError("arithmetic operation on infinite value");
  }
  return x.toDouble() - y.toDouble();
}
inline FloatVal operator*(const FloatVal& x, const FloatVal& y) {
  if (!(x.isFinite() && y.isFinite())) {
    throw ArithmeticError("arithmetic operation on infinite value");
  }
  return x.toDouble() * y.toDouble();
}
inline FloatVal operator/(const FloatVal& x, const FloatVal& y) {
  if (!(x.isFinite() && y.isFinite())) {
    throw ArithmeticError("arithmetic operation on infinite value");
  }
  return x.toDouble() / y.toDouble();
}
template <class Char, class Traits>
std::basic_ostream<Char, Traits>& operator<<(std::basic_ostream<Char, Traits>& os,
                                             const FloatVal& s) {
  if (s.isMinusInfinity()) {
    return os << "-infinity";
  }
  if (s.isPlusInfinity()) {
    return os << "infinity";
  }
  // The shortest representation that reads back as the same value
  char buf[32];
  char* end = std::to_chars(buf, buf + sizeof(buf), s.toDouble(), std::chars_format::general).ptr;
  std::string_view str(buf, end - buf);
  os << str;
  if (str.find_first_of(".e") == std::string_view::npos) {
    os << ".0";
  }
  return os;
}

inline IntVal::IntVal(const FloatVal& v)
    : _v(static_cast<long long int>(v._v)), _infinity(!v.isFinite()) {}

inline FloatVal abs(const FloatVal& x) {
  if (!x.isFinite()) {
    return FloatVal::infinity();
  }
  return x.toDouble() < 0 ? FloatVal(-x.toDouble()) : x;
}
inline FloatVal floor(const FloatVal& x) {
  if (!x.isFinite()) {
    return x;
  }
  return std::floor(x.toDouble());
}
inline FloatVal ceil(const FloatVal& x) {
  if (!x.isFinite()) {
    return x;
  }
  return std::ceil(x.toDouble());
}
/// The next representable float after \a x, upwards if \a up and downwards otherwise (infinities
/// stay the same, and zero is never negative)
inline FloatVal next_float(const FloatVal& x, bool up) {
  if (!x.isFinite()) {
    return x;
  }
  double d = std::nextafter(x.toDouble(), up ? std::numeric_limits<double>::infinity()
                                             : -std::numeric_limits<double>::infinity());
  if (!std::isfinite(d)) {
    return up ? FloatVal::infinity() : -FloatVal::infinity();
  }
  return d == 0.0 ? 0.0 : d;
}

}  // namespace MiniZinc

namespace std {
template <>
struct equal_to<MiniZinc::FloatVal> {
public:
  bool operator()(const MiniZinc::FloatVal& s0, const MiniZinc::FloatVal& s1) const {
    return s0 == s1;
  }
};
}  // namespace std

namespace std {
template <>
struct hash<MiniZinc::FloatVal> {
public:
  size_t operator()(const MiniZinc::FloatVal& s) const { return s.hash(); }
};
}  // namespace std

namespace MiniZinc {

typedef unsigned long long int UIntVal;

/// An integer set value
class IntSetVal : public ASTChunk {
public:
  /// Contiguous range
  struct Range {
    /// Range minimum
    IntVal min;
    /// Range maximum
    IntVal max;
    /// Construct range from \a m to \a n
    Range(IntVal m, IntVal n) : min(m), max(n) {}
    /// Default constructor
    Range() {}
  };

private:
  /// Return range at position \a i
  Range& get(unsigned int i) { return reinterpret_cast<Range*>(_data)[i]; }
  /// Return range at position \a i
  const Range& get(unsigned int i) const { return reinterpret_cast<const Range*>(_data)[i]; }
  /// Construct empty set
  IntSetVal() : ASTChunk(0) {}
  /// Construct set of single range
  IntSetVal(IntVal m, IntVal n);
  /// Construct set from \a s
  IntSetVal(const std::vector<Range>& s) : ASTChunk(sizeof(Range) * s.size()) {
    for (auto i = static_cast<unsigned int>(s.size()); (i--) != 0U;) {
      get(i) = s[i];
    }
  }

  /// Disabled
  IntSetVal(const IntSetVal& r);
  /// Disabled
  IntSetVal& operator=(const IntSetVal& r);

public:
  /// Return number of ranges
  unsigned int size() const { return static_cast<int>(_size / sizeof(Range)); }
  /// Return whether set is empty
  bool empty() const { return _size == 0; }
  /// Return minimum, or infinity if set is empty
  IntVal min() const {
    assert(!empty());
    return get(0).min;
  }
  /// Return maximum, or minus infinity if set is empty
  IntVal max() const {
    assert(!empty());
    return get(size() - 1).max;
  }
  /// Return minimum of range \a i
  IntVal min(unsigned int i) const {
    assert(i < size());
    return get(i).min;
  }
  /// Return maximum of range \a i
  IntVal max(unsigned int i) const {
    assert(i < size());
    return get(i).max;
  }
  /// Return width of range \a i
  IntVal width(unsigned int i) const {
    assert(i < size());
    if (min(i).isFinite() && max(i).isFinite()) {
      return max(i) - min(i) + 1;
    }
    return IntVal::infinity();
  }
  /// Return cardinality
  IntVal card() const {
    IntVal c = 0;
    for (unsigned int i = size(); (i--) != 0U;) {
      if (width(i).isFinite()) {
        c += width(i);
      } else {
        return IntVal::infinity();
      }
    }
    return c;
  }
  /// Return whether the given range is a subset of any of the contained ranges
  bool isSubset(Range r) const {
    for (unsigned int i = size(); (i--) != 0U;) {
      if (min(i) <= r.min && r.max <= max(i)) {
        return true;
      }
    }
    return false;
  }

  /// Allocate empty set from context
  static Ref<IntSetVal> a() {
    auto* r = static_cast<IntSetVal*>(ASTChunk::alloc(0));
    new (r) IntSetVal();
    return r;
  }

  /// Allocate set \f$\{m,n\}\f$ from context
  static Ref<IntSetVal> a(IntVal m, IntVal n) {
    if (m > n) {
      return a();
    }
    auto* r = static_cast<IntSetVal*>(ASTChunk::alloc(sizeof(Range)));
    new (r) IntSetVal(m, n);
    return r;
  }

  /// Allocate set using iterator \a i
  template <class I>
  static Ref<IntSetVal> ai(I& i) {
    std::vector<Range> s;
    for (; i(); ++i) {
      s.push_back(Range(i.min(), i.max()));
    }
    auto* r = static_cast<IntSetVal*>(ASTChunk::alloc(sizeof(Range) * s.size()));
    new (r) IntSetVal(s);
    return r;
  }

  /// Allocate set from vector \a s0 (may contain duplicates)
  static Ref<IntSetVal> a(const std::vector<IntVal>& s0) {
    if (s0.empty()) {
      return a();
    }
    std::vector<IntVal> s = s0;
    std::sort(s.begin(), s.end());
    std::vector<Range> ranges;
    IntVal min = s[0];
    IntVal max = min;
    for (unsigned int i = 1; i < s.size(); i++) {
      if (s[i] > max + 1) {
        ranges.emplace_back(min, max);
        min = s[i];
        max = min;
      } else {
        max = s[i];
      }
    }
    ranges.emplace_back(min, max);
    auto* r = static_cast<IntSetVal*>(ASTChunk::alloc(sizeof(Range) * ranges.size()));
    new (r) IntSetVal(ranges);
    return r;
  }
  static Ref<IntSetVal> a(const std::vector<Range>& ranges) {
    auto* r = static_cast<IntSetVal*>(ASTChunk::alloc(sizeof(Range) * ranges.size()));
    new (r) IntSetVal(ranges);
    return r;
  }
  /// Allocate the union of \a ranges (which may be unsorted, overlapping, adjacent or empty)
  static Ref<IntSetVal> aUnion(std::vector<Range> ranges) {
    ranges.erase(
        std::remove_if(ranges.begin(), ranges.end(), [](const Range& r) { return r.min > r.max; }),
        ranges.end());
    std::sort(ranges.begin(), ranges.end(),
              [](const Range& x, const Range& y) { return x.min < y.min; });
    std::vector<Range> merged;
    for (const Range& r : ranges) {
      if (!merged.empty()) {
        Range& last = merged.back();
        // Merge overlapping and adjacent ranges (r.min > last.max, so r.min - 1 cannot overflow)
        if (r.min <= last.max ||
            (r.min.isFinite() && last.max.isFinite() && r.min.toInt() - 1 == last.max.toInt())) {
          if (last.max < r.max) {
            last.max = r.max;
          }
          continue;
        }
      }
      merged.push_back(r);
    }
    return a(merged);
  }

  /// Check if set contains \a v
  bool contains(const IntVal& v) const {
    for (unsigned int i = 0; i < size(); i++) {
      if (v < min(i)) {
        return false;
      }
      if (v <= max(i)) {
        return true;
      }
    }
    return false;
  }

  /// Check if it is equal to \a s
  bool equal(const IntSetVal* s) const {
    if (size() != s->size()) {
      return false;
    }
    for (unsigned int i = 0; i < size(); i++) {
      if (min(i) != s->min(i) || max(i) != s->max(i)) {
        return false;
      }
    }
    return true;
  }
};

/// Iterator over an IntSetVal
class IntSetRanges {
protected:
  /// The set value
  const IntSetVal* _rs;
  /// The current range
  int _n;

public:
  /// Constructor
  IntSetRanges(const IntSetVal* r) : _rs(r), _n(0) {}
  /// Check if iterator is still valid
  bool operator()() const { return _n < static_cast<int>(_rs->size()); }
  /// Move to next range
  void operator++() { ++_n; }
  /// Return minimum of current range
  IntVal min() const { return _rs->min(_n); }
  /// Return maximum of current range
  IntVal max() const { return _rs->max(_n); }
  /// Return width of current range
  IntVal width() const { return _rs->width(_n); }
};

/// Print the range \a min..\a max as a member of a set literal: a single number, two numbers, or
/// a range for three or more numbers
template <class Char, class Traits>
void print_set_literal_member(std::basic_ostream<Char, Traits>& os, const IntVal& min,
                              const IntVal& max) {
  if (min == max) {
    os << min;
  } else if (min.isFinite() && max.isFinite() && max.toInt() - min.toInt() == 1) {
    os << min << "," << max;
  } else {
    os << min << ".." << max;
  }
}

/// Print \a s as a range if it is one, otherwise as a set literal of numbers and ranges
template <class Char, class Traits>
std::basic_ostream<Char, Traits>& operator<<(std::basic_ostream<Char, Traits>& os,
                                             const IntSetVal& s) {
  if (s.empty()) {
    os << "1..0";
  } else if (s.size() == 1) {
    os << s.min(0) << ".." << s.max(0);
  } else {
    os << "{";
    for (unsigned int i = 0; i < s.size(); i++) {
      if (i != 0) {
        os << ",";
      }
      print_set_literal_member(os, s.min(i), s.max(i));
    }
    os << "}";
  }
  return os;
}

/// An integer set value
class FloatSetVal : public ASTChunk {
public:
  /// Contiguous range
  struct Range {
    /// Range minimum
    FloatVal min;
    /// Range maximum
    FloatVal max;
    /// Construct range from \a m to \a n
    Range(FloatVal m, FloatVal n) : min(m), max(n) {}
    /// Default constructor
    Range() {}
  };

private:
  /// Return range at position \a i
  Range& get(unsigned int i) { return reinterpret_cast<Range*>(_data)[i]; }
  /// Return range at position \a i
  const Range& get(unsigned int i) const { return reinterpret_cast<const Range*>(_data)[i]; }
  /// Construct empty set
  FloatSetVal() : ASTChunk(0) {}
  /// Construct set of single range
  FloatSetVal(FloatVal m, FloatVal n);
  /// Construct set from \a s
  FloatSetVal(const std::vector<Range>& s) : ASTChunk(sizeof(Range) * s.size()) {
    for (auto i = static_cast<unsigned int>(s.size()); (i--) != 0U;) {
      get(i) = s[i];
    }
  }

  /// Disabled
  FloatSetVal(const FloatSetVal& r);
  /// Disabled
  FloatSetVal& operator=(const FloatSetVal& r);

public:
  /// Return number of ranges
  unsigned int size() const { return static_cast<int>(_size / sizeof(Range)); }
  /// Return whether set is empty
  bool empty() const { return _size == 0; }
  /// Return minimum, or infinity if set is empty
  FloatVal min() const { return empty() ? FloatVal::infinity() : get(0).min; }
  /// Return maximum, or minus infinity if set is empty
  FloatVal max() const { return empty() ? -FloatVal::infinity() : get(size() - 1).max; }
  /// Return minimum of range \a i
  FloatVal min(unsigned int i) const {
    assert(i < size());
    return get(i).min;
  }
  /// Return maximum of range \a i
  FloatVal max(unsigned int i) const {
    assert(i < size());
    return get(i).max;
  }
  /// Return width of range \a i
  FloatVal width(unsigned int i) const {
    assert(i < size());
    if (min(i).isFinite() && max(i).isFinite() && min(i) == max(i)) {
      return 1;
    }
    return IntVal::infinity();
  }
  /// Return cardinality
  FloatVal card() const {
    FloatVal c = 0;
    for (unsigned int i = size(); (i--) != 0U;) {
      if (width(i).isFinite()) {
        c += width(i);
      } else {
        return FloatVal::infinity();
      }
    }
    return c;
  }
  /// Return whether the given range is a subset of any of the contained ranges
  bool isSubset(Range r) const {
    for (unsigned int i = size(); (i--) != 0U;) {
      if (min(i) <= r.min && r.max <= max(i)) {
        return true;
      }
    }
    return false;
  }

  /// Allocate empty set from context
  static Ref<FloatSetVal> a() {
    auto* r = static_cast<FloatSetVal*>(ASTChunk::alloc(0));
    new (r) FloatSetVal();
    return r;
  }

  /// Allocate set \f$\{m,n\}\f$ from context
  static Ref<FloatSetVal> a(FloatVal m, FloatVal n) {
    if (m > n) {
      return a();
    }
    auto* r = static_cast<FloatSetVal*>(ASTChunk::alloc(sizeof(Range)));
    new (r) FloatSetVal(m, n);
    return r;
  }

  /// Allocate set using iterator \a i
  template <class I>
  static Ref<FloatSetVal> ai(I& i) {
    std::vector<Range> s;
    for (; i(); ++i) {
      s.push_back(Range(i.min(), i.max()));
    }
    auto* r = static_cast<FloatSetVal*>(ASTChunk::alloc(sizeof(Range) * s.size()));
    new (r) FloatSetVal(s);
    return r;
  }

  /// Allocate set from vector \a s0 (may contain duplicates)
  static Ref<FloatSetVal> a(const std::vector<FloatVal>& s0) {
    if (s0.empty()) {
      return a();
    }
    std::vector<FloatVal> s = s0;
    std::sort(s.begin(), s.end());
    std::vector<Range> ranges;
    FloatVal min = s[0];
    FloatVal max = min;
    for (unsigned int i = 1; i < s.size(); i++) {
      if (s[i] > max) {
        ranges.emplace_back(min, max);
        min = s[i];
        max = min;
      } else {
        max = s[i];
      }
    }
    ranges.emplace_back(min, max);
    auto* r = static_cast<FloatSetVal*>(ASTChunk::alloc(sizeof(Range) * ranges.size()));
    new (r) FloatSetVal(ranges);
    return r;
  }
  static Ref<FloatSetVal> a(const std::vector<Range>& ranges) {
    auto* r = static_cast<FloatSetVal*>(ASTChunk::alloc(sizeof(Range) * ranges.size()));
    new (r) FloatSetVal(ranges);
    return r;
  }
  /// Allocate the union of \a ranges (which may be unsorted, overlapping, adjacent or empty)
  static Ref<FloatSetVal> aUnion(std::vector<Range> ranges) {
    ranges.erase(
        std::remove_if(ranges.begin(), ranges.end(), [](const Range& r) { return r.min > r.max; }),
        ranges.end());
    std::sort(ranges.begin(), ranges.end(),
              [](const Range& x, const Range& y) { return x.min < y.min; });
    std::vector<Range> merged;
    for (const Range& r : ranges) {
      if (!merged.empty() && r.min <= next_float(merged.back().max, true)) {
        if (merged.back().max < r.max) {
          merged.back().max = r.max;
        }
        continue;
      }
      merged.push_back(r);
    }
    return a(merged);
  }

  /// Check if set contains \a v
  bool contains(const FloatVal& v) const {
    for (unsigned int i = 0; i < size(); i++) {
      if (v < min(i)) {
        return false;
      }
      if (v <= max(i)) {
        return true;
      }
    }
    return false;
  }

  /// Check if it is equal to \a s
  bool equal(const FloatSetVal* s) const {
    if (size() != s->size()) {
      return false;
    }
    for (unsigned int i = 0; i < size(); i++) {
      if (min(i) != s->min(i) || max(i) != s->max(i)) {
        return false;
      }
    }
    return true;
  }
};

/// Iterator over an IntSetVal
class FloatSetRanges {
  /// The set value
  const FloatSetVal* _rs;
  /// The current range
  int _n;

public:
  /// Constructor
  FloatSetRanges(const FloatSetVal* r) : _rs(r), _n(0) {}
  /// Check if iterator is still valid
  bool operator()() const { return _n < static_cast<int>(_rs->size()); }
  /// Move to next range
  void operator++() { ++_n; }
  /// Return minimum of current range
  FloatVal min() const { return _rs->min(_n); }
  /// Return maximum of current range
  FloatVal max() const { return _rs->max(_n); }
  /// Return width of current range
  FloatVal width() const { return _rs->width(_n); }
};

/// The number of significant digits needed to print \a x so that it reads back as the same value
inline int float_digits(const FloatVal& x) {
  if (!x.isFinite()) {
    return 0;
  }
  // The shortest scientific representation has the form -d.ddde+xx
  char buf[32];
  char* end =
      std::to_chars(buf, buf + sizeof(buf), x.toDouble(), std::chars_format::scientific).ptr;
  std::string_view str(buf, end - buf);
  std::string_view mantissa = str.substr(0, str.find('e'));
  return static_cast<int>(
      std::count_if(mantissa.begin(), mantissa.end(), [](char c) { return c >= '0' && c <= '9'; }));
}

/// Whether to print \a x, a bound of a range, as the open bound \a neighbour: when it is zero, or
/// has a shorter representation (e.g. `0.0..<1.0` rather than `0.0..0.9999999999999999`)
inline bool print_as_open_bound(const FloatVal& x, const FloatVal& neighbour) {
  return x.isFinite() && neighbour.isFinite() &&
         (neighbour == 0.0 || float_digits(neighbour) < float_digits(x));
}

/// Print the range \a min..\a max as a member of a set literal, with open bounds where they are
/// easier to read
template <class Char, class Traits>
void print_set_literal_member(std::basic_ostream<Char, Traits>& os, const FloatVal& min,
                              const FloatVal& max) {
  if (min == max) {
    os << min;
    return;
  }
  FloatVal below = next_float(min, false);
  FloatVal above = next_float(max, true);
  bool minOpen = print_as_open_bound(min, below);
  bool maxOpen = print_as_open_bound(max, above);
  os << (minOpen ? below : min) << (minOpen ? "<.." : "..") << (maxOpen ? "<" : "")
     << (maxOpen ? above : max);
}

/// Print \a s as a closed range if it is one, otherwise as a set literal of numbers and ranges
template <class Char, class Traits>
std::basic_ostream<Char, Traits>& operator<<(std::basic_ostream<Char, Traits>& os,
                                             const FloatSetVal& s) {
  if (s.empty()) {
    return os << "1.0..0.0";
  }
  std::ostringstream member;
  print_set_literal_member(member, s.min(0), s.max(0));
  if (s.size() == 1 && s.min(0) != s.max(0) && member.str().find('<') == std::string::npos) {
    return os << member.str();
  }
  os << "{";
  for (unsigned int i = 0; i < s.size(); i++) {
    if (i != 0) {
      os << ",";
    }
    print_set_literal_member(os, s.min(i), s.max(i));
  }
  return os << "}";
}
}  // namespace MiniZinc
