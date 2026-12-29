//
// Created by Kentaro Kawai on 2023/04/05.
//

#ifndef PLAIN_PLAOBJMODEL_HPP
#define PLAIN_PLAOBJMODEL_HPP

#include <map>
#include <list>
#include <queue>
#include <functional>

#include "plain/core/object/PLAObject.hpp"
#include "plain/core/property/PLAProperty.hpp"
#include "plain/core/PLAPropertyType.hpp"
#include "plain/core/PLAFunctionCode.hpp"

#include "grain/object/GRAOBJListener.hpp"
#include "grain/object/GRAOBJFunctor.hpp"

class PLAAGTModel;

struct PLAPropertyChange {
  PLAString propertyName;
  PLAProperty oldValue;
  PLAProperty newValue;

  PLAPropertyChange(const PLAString &aName,
                    const PLAProperty &aOldValue,
                    const PLAProperty &aNewValue)
    : propertyName(aName), oldValue(aOldValue), newValue(aNewValue) {}
};

class PLAOBJModel :
public PLAObject,
private GRAOBJBinder<PLAOBJModel>::Item
{
  using Binder = GRAOBJBinder<PLAOBJModel>;
  static const std::map<Binder::Error, const char *> kBinderErrorMessages;

  std::map<PLAString, PLAProperty> _properties =
    std::map<PLAString, PLAProperty>();
  std::list<PLAOBJModel *> _models = {};

public:
  using PLAModelItem = GRAOBJBinder<PLAOBJModel>::Item;
  using PLAModelError = GRAOBJBinder<PLAOBJModel>::Error;
  using Listener = GRAOBJListener<PLAAGTModel, PLAFunctionCode::Model>;
  using Functor = GRAOBJFunctor<PLAAGTModel, PLAFunctionCode::Model>;
  using PropertyFunctor = std::function<void(PLAAGTModel, const PLAPropertyChange &)>;

private:
  std::list<Listener *> _listeners = {};
  Functor _functor = Functor();
  std::map<PLAString, PropertyFunctor> _propertyFunctors = {};
  std::queue<PLAPropertyChange> _changeQueue = {};

public:
  static const char *GetBinderErrorMessage(Binder::Error aError);
  static PLAOBJModel *Create();
  static PLAOBJModel *Create(const PLAString &aName);
  static PLAOBJModel *Object(const PLAString &aName);
  static PLAOBJModel *Object(PLAId aId);
  static PLAOBJModel *ObjectWithTag(PLAId aTag);
  void Bind() override;

protected:
  PLAOBJModel();
  explicit PLAOBJModel(PLAString aName);
  void Unbind() override;

public:
  ~PLAOBJModel();

  void Init();

  PLAAGTModel AssignAgent();
  void AddModel(PLAOBJModel *aModel);

  void AddListener(Listener *aListener);
  void RemoveListener(Listener *aListener);
  void SetFunction(PLAFunctionCode::Model aKey,
                   const std::function<void(PLAAGTModel)> &aFunc);
  void SetFunctionForProperty(const PLAString &aPropertyName,
                              const PropertyFunctor &aFunc);
  void Flush();

  const PLAProperty &GetProperty(const PLAString &aKey);
  void SetProperty(const PLAString &aKey, const PLAProperty &aProperty);

  /// Non-asserting existence check (SetProperty/GetProperty assert on miss)
  PLABool HasProperty(const PLAString &aName) const;

  /// Non-asserting type lookup: PLAPropertyType::None when the property is absent
  PLAPropertyType GetPropertyType(const PLAString &aName) const;

  const std::list<PLAOBJModel *> *GetModels() const { return &_models; };

  PLABool GetBool(const PLAString &aName) const;
  PLAInt GetInt(const PLAString &aName) const;
  PLAUInt GetUInt(const PLAString &aName) const;
  PLAFloat GetFloat(const PLAString &aName) const;
  const std::string &GetString(const PLAString &aName) const;

  const PLAVec2f &GetVec2f(const PLAString &aName) const;
  const PLAVec3f &GetVec3f(const PLAString &aName) const;
  const PLAVec4f &GetVec4f(const PLAString &aName) const;
  const PLAVec2i &GetVec2i(const PLAString &aName) const;
  const PLAVec3i &GetVec3i(const PLAString &aName) const;
  const PLAVec4i &GetVec4i(const PLAString &aName) const;
  const PLAVec2s &GetVec2s(const PLAString &aName) const;
  const PLAVec3s &GetVec3s(const PLAString &aName) const;
  const PLAVec4s &GetVec4s(const PLAString &aName) const;

  void SetBool(const PLAString &aName, PLABool aValue);
  void SetInt(const PLAString &aName, PLAInt aValue);
  void SetUInt(const PLAString &aName, PLAUInt aValue);
  void SetFloat(const PLAString &aName, PLAFloat aValue);
  void SetString(const PLAString &aName, const std::string &aValue);

  void SetVec2f(const PLAString &aName, const PLAVec2f &aValue);
  void SetVec3f(const PLAString &aName, const PLAVec3f &aValue);
  void SetVec4f(const PLAString &aName, const PLAVec4f &aValue);
  void SetVec2i(const PLAString &aName, const PLAVec2i &aValue);
  void SetVec3i(const PLAString &aName, const PLAVec3i &aValue);
  void SetVec4i(const PLAString &aName, const PLAVec4i &aValue);
  void SetVec2s(const PLAString &aName, const PLAVec2s &aValue);
  void SetVec3s(const PLAString &aName, const PLAVec3s &aValue);
  void SetVec4s(const PLAString &aName, const PLAVec4s &aValue);

  PLAId GetModelTag() const;
  void SetModelTag(PLAId aTag);

  void PrintModels() const;

  const char *GetModelTypeName() const;

private:
  void EnqueueChange(const PLAString &aName, const PLAProperty &aOldValue);
  void ValidateNameIsNotEmpty(const PLAString &aName) const;
  void ValidatePropertyIsExist(const PLAString &aName) const;

  //-- GRAOBJBinder::Item --/////////////////////////////////////////////////////////
private:
  const char *GetBinderItemTypeName() const override;

// Manager /////////////////////////////////////////////////////////////////////
public:
  class Manager: public GRAOBJBinder<PLAOBJModel>
  {
    static Manager _instance;

    Manager();

  public:
    static Manager *Instance() { return &_instance; };
    static PLAOBJModel *Model(const PLAString &aKey);

    ~Manager();

    void Init();
    void Flush();

    const PLAOBJModel *GetModel(const PLAString &aName) const;
    void PrintModels() const;
  };
};


#endif //PLAIN_PLAOBJMODEL_HPP
