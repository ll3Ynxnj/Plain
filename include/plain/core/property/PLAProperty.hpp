//
// Created by Kentaro Kawai on 2021/09/07.
//

#ifndef PLAIN_PLAPROPERTY_HPP
#define PLAIN_PLAPROPERTY_HPP

#include <string>
#include "plain/core/primitive/PLAPRMType.hpp"
#include "plain/core/primitive/PLAPRMColor.hpp"
#include "plain/core/primitive/PLAPRMVector.hpp"
#include "plain/core/PLAPropertyType.hpp"

class PLAProperty
{
public:
  static const PLAProperty kNone; // typeless

  //-- None: zero-filled values --
  static const PLAProperty kBoolNone;
  static const PLAProperty kIntNone;
  static const PLAProperty kUIntNone;  // it may be abolished
  static const PLAProperty kFloatNone;
  static const PLAProperty kColorNone;
  static const PLAProperty kVec2fNone;
  static const PLAProperty kVec3fNone;
  static const PLAProperty kVec4fNone;
  static const PLAProperty kVec2iNone;
  static const PLAProperty kVec3iNone;
  static const PLAProperty kVec4iNone;
  static const PLAProperty kVec2sNone; // it may be abolished
  static const PLAProperty kVec3sNone; // it may be abolished
  static const PLAProperty kVec4sNone; // it may be abolished
  static const PLAProperty kStringNone;

  //-- Norm: one-filled values --
  static const PLAProperty kBoolNorm;
  static const PLAProperty kIntNorm;
  static const PLAProperty kUIntNorm;  // it may be abolished
  static const PLAProperty kFloatNorm;
  static const PLAProperty kColorNorm;
  static const PLAProperty kVec2fNorm;
  static const PLAProperty kVec3fNorm;
  static const PLAProperty kVec4fNorm;
  static const PLAProperty kVec2iNorm;
  static const PLAProperty kVec3iNorm;
  static const PLAProperty kVec4iNorm;
  static const PLAProperty kVec2sNorm; // it may be abolished
  static const PLAProperty kVec3sNorm; // it may be abolished
  static const PLAProperty kVec4sNorm; // it may be abolished

private:
  union Value {
    PLABool b;
    PLAFloat f;
    PLAInt i;
    PLAUInt ui;   // it may be abolished
    PLAColor c;
    PLAVec2f v2f;
    PLAVec3f v3f;
    PLAVec4f v4f;
    PLAVec2i v2i;
    PLAVec3i v3i;
    PLAVec4i v4i;
    PLAVec2s v2s; // it may be abolished
    PLAVec3s v3s; // it may be abolished
    PLAVec4s v4s; // it may be abolished

    Value(): b(0) {};
  };
  PLAPropertyType _type = PLAPropertyType::None;
  Value _value = Value();
  std::string _stringValue;  // Stored separately (union cannot hold std::string)

public:
  PLAProperty() {};
  PLAProperty(PLAPropertyType aType);
  PLAProperty(PLABool aValue):
    _type(PLAPropertyType::Bool) { _value.b = PLABool(aValue); };
  PLAProperty(PLAInt aValue):
    _type(PLAPropertyType::Int) { _value.i = PLAInt(aValue); };
  PLAProperty(PLAUInt aValue): // it may be abolished
    _type(PLAPropertyType::UInt) { _value.ui = PLAInt(aValue); };
  PLAProperty(PLAFloat aValue):
    _type(PLAPropertyType::Float) { _value.f = PLAFloat(aValue); };
  PLAProperty(PLAColor aValue):
    _type(PLAPropertyType::Color) { _value.c = PLAColor(aValue); };
  PLAProperty(const PLAVec2f &aValue):
    _type(PLAPropertyType::Vec2f) { _value.v2f = PLAVec2f(aValue); };
  PLAProperty(const PLAVec3f &aValue):
    _type(PLAPropertyType::Vec3f) { _value.v3f = PLAVec3f(aValue); };
  PLAProperty(const PLAVec4f &aValue):
    _type(PLAPropertyType::Vec4f) { _value.v4f = PLAVec4f(aValue); };
  PLAProperty(const PLAVec2i &aValue):
    _type(PLAPropertyType::Vec2i) { _value.v2i = PLAVec2i(aValue); };
  PLAProperty(const PLAVec3i &aValue):
    _type(PLAPropertyType::Vec3i) { _value.v3i = PLAVec3i(aValue); };
  PLAProperty(const PLAVec4i &aValue):
    _type(PLAPropertyType::Vec4i) { _value.v4i = PLAVec4i(aValue); };
  PLAProperty(const PLAVec2s &aValue): // it may be abolished
    _type(PLAPropertyType::Vec2s) { _value.v2s = PLAVec2s(aValue); };
  PLAProperty(const PLAVec3s &aValue): // it may be abolished
    _type(PLAPropertyType::Vec3s) { _value.v3s = PLAVec3s(aValue); };
  PLAProperty(const PLAVec4s &aValue): // it may be abolished
    _type(PLAPropertyType::Vec4s) { _value.v4s = PLAVec4s(aValue); };
  PLAProperty(const std::string &aValue):
    _type(PLAPropertyType::String), _stringValue(aValue) {};
  PLAProperty(const char *aValue):
    _type(PLAPropertyType::String), _stringValue(aValue ? aValue : "") {};

  ~PLAProperty() {};// delete _value; _value = nullptr; };

  void Print();

  PLAPropertyType GetPropertyType() const { return _type; };

  PLABool GetBool() const;
  PLAInt GetInt() const;
  PLAUInt GetUInt() const;          // it may be abolished
  PLAFloat GetFloat() const;
  const PLAColor &GetColor() const;
  const PLAVec2f &GetVec2f() const;
  const PLAVec3f &GetVec3f() const;
  const PLAVec4f &GetVec4f() const;
  const PLAVec2i &GetVec2i() const;
  const PLAVec3i &GetVec3i() const;
  const PLAVec4i &GetVec4i() const;
  const PLAVec2s &GetVec2s() const; // it may be abolished
  const PLAVec3s &GetVec3s() const; // it may be abolished
  const PLAVec4s &GetVec4s() const; // it may be abolished
  const std::string &GetString() const;

  void Set(const PLAProperty &aProperty);

  void SetBool(PLABool aValue);
  void SetInt(PLAInt aValue);
  void SetUInt(PLAUInt aValue);          // it may be abolished
  void SetFloat(PLAFloat aValue);
  void SetColor(const PLAColor &aValue);
  void SetVec2f(const PLAVec2f &aValue);
  void SetVec3f(const PLAVec3f &aValue);
  void SetVec4f(const PLAVec4f &aValue);
  void SetVec2i(const PLAVec2i &aValue);
  void SetVec3i(const PLAVec3i &aValue);
  void SetVec4i(const PLAVec4i &aValue);
  void SetVec2s(const PLAVec2s &aValue); // it may be abolished
  void SetVec3s(const PLAVec3s &aValue); // it may be abolished
  void SetVec4s(const PLAVec4s &aValue); // it may be abolished
  void SetString(const std::string &aValue);


  /// Operators for addition ///////////////////////////////////////////////////

  PLAProperty operator +(const PLAProperty &aProperty) const;

  PLAProperty operator +(PLAInt aValue) const;
  PLAProperty operator +(PLAUInt aValue) const;         // it may be abolished
  PLAProperty operator +(PLAFloat aValue) const;
  PLAProperty operator +(const PLAVec2f &aValue) const;
  PLAProperty operator +(const PLAVec3f &aValue) const;
  PLAProperty operator +(const PLAVec4f &aValue) const;
  PLAProperty operator +(const PLAColor &aValue) const;
  PLAProperty operator +(const PLAVec2i &aValue) const;
  PLAProperty operator +(const PLAVec3i &aValue) const;
  PLAProperty operator +(const PLAVec4i &aValue) const;
  PLAProperty operator +(const PLAVec2s &aValue) const; // it may be abolished
  PLAProperty operator +(const PLAVec3s &aValue) const; // it may be abolished
  PLAProperty operator +(const PLAVec4s &aValue) const; // it may be abolished

  void operator +=(const PLAProperty &aProperty);

  void operator +=(PLAInt aValue);
  void operator +=(PLAUInt aValue);         // it may be abolished
  void operator +=(PLAFloat aValue);
  void operator +=(const PLAVec2f &aValue);
  void operator +=(const PLAVec3f &aValue);
  void operator +=(const PLAVec4f &aValue);
  void operator +=(const PLAColor &aValue);
  void operator +=(const PLAVec2i &aValue);
  void operator +=(const PLAVec3i &aValue);
  void operator +=(const PLAVec4i &aValue);
  void operator +=(const PLAVec2s &aValue); // it may be abolished
  void operator +=(const PLAVec3s &aValue); // it may be abolished
  void operator +=(const PLAVec4s &aValue); // it may be abolished


  /// Operators for subtraction ////////////////////////////////////////////////

  PLAProperty operator -(const PLAProperty &aProperty) const;

  PLAProperty operator -(PLAInt aValue) const;
  PLAProperty operator -(PLAUInt aValue) const;         // it may be abolished
  PLAProperty operator -(PLAFloat aValue) const;
  PLAProperty operator -(const PLAVec2f &aValue) const;
  PLAProperty operator -(const PLAVec3f &aValue) const;
  PLAProperty operator -(const PLAVec4f &aValue) const;
  PLAProperty operator -(const PLAColor &aValue) const;
  PLAProperty operator -(const PLAVec2i &aValue) const;
  PLAProperty operator -(const PLAVec3i &aValue) const;
  PLAProperty operator -(const PLAVec4i &aValue) const;
  PLAProperty operator -(const PLAVec2s &aValue) const; // it may be abolished
  PLAProperty operator -(const PLAVec3s &aValue) const; // it may be abolished
  PLAProperty operator -(const PLAVec4s &aValue) const; // it may be abolished

  void operator -=(const PLAProperty &aProperty);

  void operator -=(PLAInt aValue);
  void operator -=(PLAUInt aValue);         // it may be abolished
  void operator -=(PLAFloat aValue);
  void operator -=(const PLAVec2f &aValue);
  void operator -=(const PLAVec3f &aValue);
  void operator -=(const PLAVec4f &aValue);
  void operator -=(const PLAColor &aValue);
  void operator -=(const PLAVec2i &aValue);
  void operator -=(const PLAVec3i &aValue);
  void operator -=(const PLAVec4i &aValue);
  void operator -=(const PLAVec2s &aValue); // it may be abolished
  void operator -=(const PLAVec3s &aValue); // it may be abolished
  void operator -=(const PLAVec4s &aValue); // it may be abolished


  /// Operators for multiplication /////////////////////////////////////////////

  PLAProperty operator *(const PLAProperty &aProperty) const;

  PLAProperty operator *(PLAInt aValue) const;
  PLAProperty operator *(PLAUInt aValue) const;   // it may be abolished
  PLAProperty operator *(PLAFloat aValue) const;
  PLAProperty operator *(const PLAColor &aValue) const;

  void operator *=(const PLAProperty &aProperty);

  void operator *=(PLAInt aValue);
  void operator *=(PLAUInt aValue);         // it may be abolished
  void operator *=(PLAFloat aValue);
  void operator *=(const PLAColor &aValue);


  /// Scale (component-wise multiplication for Vec3f) //////////////////////////

  void Scale(const PLAProperty &aProperty);
  void Scale(const PLAVec3f &aValue);


  /// Operators for division ///////////////////////////////////////////////////

  PLAProperty operator /(const PLAProperty &aProperty) const;

  PLAProperty operator /(PLAInt aValue) const;
  PLAProperty operator /(PLAUInt aValue) const;         // it may be abolished
  PLAProperty operator /(PLAFloat aValue) const;
  PLAProperty operator /(const PLAColor &aValue) const;

  void operator /=(const PLAProperty &aProperty);

  void operator /=(PLAInt aValue);
  void operator /=(PLAUInt aValue);         // it may be abolished
  void operator /=(PLAFloat aValue);
  void operator /=(const PLAColor &aValue);
};

#endif //PLAIN_PLAPROPERTY_HPP
