#ifndef PROTO_UTILS_H
#define PROTO_UTILS_H

#include <string>
#include <functional>

namespace convo {
   std::string camelCaseToUnderscore(const std::string&);
   std::string underscoreToCamelCase(const std::string&);
   std::string unchanged(const std::string&);
}

//#ifndef DISABLE_CAPNP
#include <capnp/dynamic.h>
#include <capnp/serialize.h>
#include <capnp/serialize-packed.h>
#ifdef USE_JSON_FROM_JWT
#include <jwt/json/json.hpp>
#else
#include <nlohmann/json.hpp>
#endif
#ifdef BUILD_ARMORY
#include "Utils/BinaryData.h"
#endif

//#define CAPNP_PACKED_SER_DESER

namespace capn {
   struct Serialize {
      virtual std::string operator()(capnp::MessageBuilder&) const = 0;
   };
   struct SerializeFlat : public Serialize {
      std::string operator()(capnp::MessageBuilder&) const override;
   };
   struct SerializePacked : public Serialize {
      std::string operator()(capnp::MessageBuilder&) const override;
   };
#ifdef CAPNP_PACKED_SER_DESER
   using serialize = SerializePacked;
#else
   using serialize = SerializeFlat;
#endif

   capnp::FlatArrayMessageReader flatReader(const std::string&);
#ifdef BUILD_ARMORY
   capnp::FlatArrayMessageReader flatReader(const BinaryData&);
#endif
   capnp::PackedMessageReader packedReader(const std::string&);
#ifdef CAPNP_PACKED_SER_DESER
   capnp::PackedMessageReader reader(const std::string&);
#else
   capnp::FlatArrayMessageReader reader(const std::string&);
#endif

   using NamesConverter = std::function<std::string(const std::string&)>;
   using SkipVal = std::function<bool(const capnp::DynamicValue::Reader&)>;

   bool skipEmpty(const capnp::DynamicValue::Reader&);
   bool keepAllVals(const capnp::DynamicValue::Reader&);

   nlohmann::json toJson(const capnp::DynamicValue::Reader& value
      , const NamesConverter& lbdNames = convo::camelCaseToUnderscore
      , const SkipVal& lbdSkip = skipEmpty);
   std::string toJsonStr(const capnp::DynamicValue::Reader& value
      , bool truncateBigFields = false
      , const NamesConverter& lbdNames = convo::camelCaseToUnderscore
      , const SkipVal& lbdSkip = keepAllVals, bool resolveEnums = true);
   bool fromJson(const nlohmann::json& json, capnp::DynamicStruct::Builder msg
      , const capn::NamesConverter& lbdNames = convo::underscoreToCamelCase);
}
//#endif   //DISABLE_CAPNP

#endif   //PROTO_UTILS_H
