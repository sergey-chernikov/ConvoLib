#include "ProtoUtils.h"
#include <set>
#include <nlohmann/json.hpp>
#include "base/StringUtils.h"

#ifndef DISABLE_CAPNP

std::string capn::SerializeFlat::operator()(capnp::MessageBuilder& msg) const
{
   const auto& dataArr = capnp::messageToFlatArray(msg);
   const auto& bytes = dataArr.asBytes();
   return std::string(bytes.begin(), bytes.end());
}

std::string capn::SerializePacked::operator()(capnp::MessageBuilder& msg) const
{
   kj::VectorOutputStream strm;
   capnp::writePackedMessage(strm, msg);
   const auto& bytes = strm.getArray();
   return std::string(bytes.begin(), bytes.end());
}

capnp::FlatArrayMessageReader capn::flatReader(const std::string& buf)
{
   const kj::ArrayPtr<const capnp::word> words(reinterpret_cast<const capnp::word*>
      (buf.data()), buf.size() / sizeof(capnp::word));
   return capnp::FlatArrayMessageReader(words);
}
#ifdef BUILD_ARMORY
capnp::FlatArrayMessageReader capn::flatReader(const BinaryData& buf)
{
   kj::ArrayPtr<const capnp::word> words(reinterpret_cast<const capnp::word*>
      (buf.getPtr()), buf.getSize() / sizeof(capnp::word));
   return capnp::FlatArrayMessageReader(words);
}
#endif
capnp::PackedMessageReader capn::packedReader(const std::string& buf)
{
   kj::ArrayInputStream strm({ (kj::byte*)buf.data(), buf.size() });
   return capnp::PackedMessageReader(strm);
}

#ifdef CAPNP_PACKED_SER_DESER
capnp::PackedMessageReader capn::reader(const std::string& s)
{
   return packedReader(s);
}
#else
capnp::FlatArrayMessageReader capn::reader(const std::string& s)
{
   return flatReader(s);
}
#endif

#endif DISABLE_CAPNP


std::string convo::unchanged(const std::string& name)
{
   return name;
}

std::string convo::camelCaseToUnderscore(const std::string& name)
{
   if (name.empty()) {
      return {};
   }
   std::set<int> capitals;
   for (int i = 1; i < name.length(); ++i) {
      if (!std::isupper(name.at(i))) {
         if ((i > 2) && std::isupper(name.at(i - 1)) && std::isupper(name.at(i - 2))) {
            capitals.insert(i);
         }
         continue;
      }
      if (std::isupper(name.at(i - 1))) {
         continue;
      }
      capitals.insert(i);
   }
   std::string result;
   result.reserve(name.size() + capitals.size());
   for (int i = 0; i < name.length(); ++i) {
      const auto c = name.at(i);
      if (capitals.find(i) != capitals.end()) {
         result.push_back('_');
      }
      if (std::isupper(c)) {
         if ((i > 0) && std::isupper(name.at(i - 1))) {
            result.push_back(c);
         }
         else if (((i + 1) < name.length()) && std::isupper(name.at(i + 1))) {
            result.push_back(c);
         }
         else {
            result.push_back(std::tolower(c));
         }
      }
      else {
         result.push_back(c);
      }
   }
   return result;
}

std::string convo::underscoreToCamelCase(const std::string& name)
{
   if (name.empty()) {
      return {};
   }
   std::string result;
   result.reserve(name.length());
   for (int i = 0; i < name.length(); ++i) {
      const auto c = name.at(i);
      if (c == '_') {
         continue;
      }
      if ((i > 0) && (name.at(i - 1) == '_')) {
         if ((i > 1) && std::isupper(name.at(i - 2))) {
            result.push_back(c);
         }
         else {
            result.push_back(std::toupper(c));
         }
      }
      else {
         result.push_back(c);
      }
   }
   return result;
}

#include <capnp/common.h>
#include <capnp/dynamic.h>

namespace capn {
   namespace internal {
      bool toJson(const capnp::DynamicValue::Reader& value, nlohmann::json& json
         , const capn::NamesConverter& lbdNames, const capn::SkipVal& lbdSkip
         , bool resolveEnums)
      {
         if (lbdSkip(value)) {
            return false;
         }
         switch (value.getType()) {
         case capnp::DynamicValue::VOID:
            json = {};
            break;
         case capnp::DynamicValue::BOOL:
            json = value.as<bool>();
            break;
         case capnp::DynamicValue::INT:
            json = value.as<int64_t>();
            break;
         case capnp::DynamicValue::UINT:
            json = value.as<uint64_t>();
            break;
         case capnp::DynamicValue::FLOAT:
            json = value.as<double>();
            break;
         case capnp::DynamicValue::TEXT:
            json = std::string{ value.as<capnp::Text>() };
            break;
         case capnp::DynamicValue::LIST: {
            json = nlohmann::json::array();
            for (const auto& element : value.as<capnp::DynamicList>()) {
               if (lbdSkip && lbdSkip(element)) { continue; }
               nlohmann::json jsonElem;
               if (internal::toJson(element, jsonElem, lbdNames, lbdSkip
                  , resolveEnums)) {
                  json.emplace_back(std::move(jsonElem));
               }
            }
            break;
         }
         case capnp::DynamicValue::ENUM: {
            const auto& enumValue = value.as<capnp::DynamicEnum>();
            if (resolveEnums) {
               KJ_IF_MAYBE(enumerant, enumValue.getEnumerant()) {
                  json = enumerant->getProto().getName().cStr();
               } else {   // Unknown enum value; output raw number.
                  json = enumValue.getRaw();
               }
            }
            else {
               json = enumValue.getRaw();
            }
            break;
         }
         case capnp::DynamicValue::STRUCT: {
            const auto& structValue = value.as<capnp::DynamicStruct>();
            for (const auto& field : structValue.getSchema().getFields()) {
               if (!structValue.has(field)) {
                  continue;
               }
               const auto& val = structValue.get(field);
               if (lbdSkip && lbdSkip(val)) { continue; }
               const auto& fieldName = lbdNames(field.getProto().getName());
               auto& jsonVal = json[fieldName];
               internal::toJson(val, jsonVal, lbdNames, lbdSkip, resolveEnums);
            }
            break;
         }
         default: break;
         }
         return true;
      }

      size_t estimateUIntSize(const uint64_t ui)
      {
         if (ui < 100) {
            return 2;
         }
         else if (ui < 1000) {
            return 4;
         }
         else if (ui < 100000) {
            return 6;
         }
         else if (ui < 10000000) {
            return 8;
         }
         else if (ui < 1000000000000) {
            return 12;
         }
         return 20;
      }

      size_t estimateIntSize(const int64_t i)
      {
         if (i >= 0) {
            return estimateUIntSize(i);
         }
         return (estimateUIntSize(-i) + 1);
      }

      size_t estimateDoubleSize(const double d)
      {
         const double pd = std::abs(d);
         size_t result = 18;
         if (pd < 100) {
            result = 2;
         }
         else if (pd < 1000) {
            result = 4;
         }
         else if (pd < 100000) {
            result = 6;
         }
         else if (pd < 10000000.0) {
            result = 8;
         }
         else if (pd < 100000000000.0) {
            result = 12;
         }
         if (d < 0) {
            result++;
         }
         return result;
      }

      bool estimateJsonSize(const capnp::DynamicValue::Reader& value, size_t& sz
         , const capn::SkipVal& lbdSkip)
      {
         if (lbdSkip(value)) {
            return false;
         }
         switch (value.getType()) {
         case capnp::DynamicValue::VOID:
            sz += 4;    //null
            break;
         case capnp::DynamicValue::BOOL:
            sz += value.as<bool>() ? 4 : 5;
            break;
         case capnp::DynamicValue::INT:
            sz += estimateIntSize(value.as<int64_t>());
            break;
         case capnp::DynamicValue::UINT:
            sz += estimateUIntSize(value.as<uint64_t>());
            break;
         case capnp::DynamicValue::FLOAT:
            sz += estimateDoubleSize(value.as<double>());
            break;
         case capnp::DynamicValue::TEXT:
            sz += value.as<capnp::Text>().size() + 2;
            break;
         case capnp::DynamicValue::LIST: {
            sz += 2;   // '[]'
            for (const auto& element : value.as<capnp::DynamicList>()) {
               nlohmann::json jsonElem;
               if (internal::estimateJsonSize(element, sz, lbdSkip)) {
                  sz++;    // for comma
               }
            }
            break;
         }
         case capnp::DynamicValue::ENUM:
            sz += 2;
            break;
         case capnp::DynamicValue::STRUCT: {
            const auto& structValue = value.as<capnp::DynamicStruct>();
            for (const auto& field : structValue.getSchema().getFields()) {
               if (!structValue.has(field)) {
                  continue;
               }
               sz += field.getProto().getName().size() + 7;  // quotes, colon, potential underscores
               internal::estimateJsonSize(structValue.get(field), sz, lbdSkip);
            }
            break;
         }
         default: break;
         }
         return true;
      }

      std::string dumpData(const kj::ArrayPtr<const char>& data
         , bool truncateBigFields = false)
      {
         if (truncateBigFields && (data.size() >= 1024)) {
            return "[" + std::to_string(data.size()) + " bytes]";
         }
         bool allPrintable = true;
         for (const unsigned char c : data) {
            if ((c < 32) || (c > 126)) {
               allPrintable = false;
               break;
            }
         }
         if (allPrintable) {
            std::string s;
            for (const char c : data) {
               if (c == '"') {
                  s += '\\', s += '"';
               } else {
                  s += c;
               }
            }
            return s;
         }
         else {
            const std::vector<uint8_t>& dataVec{data.begin(), data.end()};
            return convo::toHex(dataVec);
         }
      }

      void toJsonStr(const capnp::DynamicValue::Reader& value, const std::string& key
         , std::string& s, const capn::NamesConverter& lbdNames
         , const capn::SkipVal& lbdSkip, bool &first, bool resolveEnums
         , bool truncateBigFields = false)
      {
         if (lbdSkip && lbdSkip(value)) {
            return;
         }
         if (key.empty()) {   //array
            if (first) {
               first = false;
            } else {
               s.push_back(',');
            }
         }
         else {
            if (first) {
               first = false;
            } else {
               s.push_back(',');
            }
            if (key != ".") {
               s.push_back('"');
               s += lbdNames(key) + "\":";
            }
         }

         switch (value.getType()) {
         case capnp::DynamicValue::VOID:
            s.append("null");
            break;

         case capnp::DynamicValue::BOOL:
            s += value.as<bool>() ? "true" : "false";
            break;

         case capnp::DynamicValue::INT:
            s += std::to_string(value.as<int64_t>());
            break;

         case capnp::DynamicValue::UINT:
            s += std::to_string(value.as<uint64_t>());
            break;

         case capnp::DynamicValue::FLOAT:
            s += std::to_string(value.as<double>());
            break;

         case capnp::DynamicValue::DATA:
            s.push_back('"');
            s.append(dumpData(value.as<capnp::Data>().asChars(), truncateBigFields));
            s.push_back('"');
            break;

         case capnp::DynamicValue::TEXT:
            s.push_back('"');
            {
               const auto& text = value.as<capnp::Text>();
               if (truncateBigFields && (text.size() > 1024)) {
                  s.append("[" + std::to_string(text.size()) + " chars]");
               }
               else {
                  s.append(text);
               }
            }
            s.push_back('"');
            break;

         case capnp::DynamicValue::LIST: {
            s.push_back('[');
            bool first = true;
            for (const auto& element : value.as<capnp::DynamicList>()) {
               internal::toJsonStr(element, {}, s, lbdNames, lbdSkip, first
                  , resolveEnums, truncateBigFields);
            }
            s.push_back(']');
            break;
         }
         case capnp::DynamicValue::ENUM: {
            const auto& enumValue = value.as<capnp::DynamicEnum>();
            if (resolveEnums) {
               KJ_IF_MAYBE(enumerant, enumValue.getEnumerant()) {
                  s.push_back('"');
                  s.append(enumerant->getProto().getName());
                  s.push_back('"');
               } else {  // Unknown enum value; output raw number.
                  s.append(std::to_string(enumValue.getRaw()));
               }
            }
            else {
               s.append(std::to_string(enumValue.getRaw()));
            }
            break;
         }
         case capnp::DynamicValue::STRUCT: {
            s.push_back('{');
            const auto& structValue = value.as<capnp::DynamicStruct>();
            bool first = true;
            for (const auto& field : structValue.getSchema().getFields()) {
               if (!structValue.has(field)) {
                  continue;
               }
               internal::toJsonStr(structValue.get(field), field.getProto().getName()
                  , s, lbdNames, lbdSkip, first, resolveEnums, truncateBigFields);
            }
            s.push_back('}');
            break;
         }
         default:
            s += "<unknown field type " + std::to_string(value.getType()) + ">";
            break;
         }
      }

   }    //internal

   bool skipEmpty(const capnp::DynamicValue::Reader& value)
   {
      switch (value.getType()) {
      case capnp::DynamicValue::TEXT:
         return !value.as<capnp::Text>().size();
      case capnp::DynamicValue::DATA:
         return !value.as<capnp::Data>().size();
      case capnp::DynamicValue::LIST:
         return !value.as<capnp::DynamicList>().size();
      case capnp::DynamicValue::VOID:
         return true;
      default:
         return false;
      }
   }

   bool skipUnset(const capnp::DynamicValue::Reader& value)
   {
      return true;
   }

   bool keepAllVals(const capnp::DynamicValue::Reader&)
   {
      return false;
   }

   nlohmann::json toJson(const capnp::DynamicValue::Reader& value
      , const capn::NamesConverter& lbdNames, const capn::SkipVal& lbdSkip)
   {
      nlohmann::json result;
      internal::toJson(value, result, lbdNames, lbdSkip, false);
      return result;
   }

   std::string toJsonStr(const capnp::DynamicValue::Reader& value
      , bool truncateBigFields, const capn::NamesConverter& lbdNames
      , const capn::SkipVal& lbdSkip, bool resolveEnums)
   {
      std::string result;
      bool first = true;
      internal::toJsonStr(value, ".", result, lbdNames, lbdSkip, first, resolveEnums
         , truncateBigFields);
      return result;
   }

   bool fromJson(const nlohmann::json& json, capnp::DynamicStruct::Builder msg
      , const capn::NamesConverter& lbdNames)
   {
      bool result = true;
      for (auto it = json.cbegin(); it != json.cend(); ++it) {
         if (it->is_object()) {
            if (it->is_null() || it->empty()) {
               msg.set(lbdNames(it.key()), capnp::Void());
            }
            else {
               auto msgStruct = msg.init(lbdNames(it.key())).as<capnp::DynamicStruct>();
               fromJson(*it, msgStruct);
            }
         }
         else if (it->is_array()) {
            const auto& jsonArr = *it;
            auto msgArr = msg.init(lbdNames(it.key()), (unsigned)jsonArr.size()).as<capnp::DynamicList>();
            for (int i = 0; i < jsonArr.size(); ++i) {
               auto msgStruct = msgArr[i].as<capnp::DynamicStruct>();
               fromJson(jsonArr.at(i), msgStruct);
            }
         }
         else if (it->is_boolean()) {
            msg.set(lbdNames(it.key()), it->get<bool>());
         }
         else if (it->is_number_integer()) {
            msg.set(lbdNames(it.key()), it->get<int32_t>());
         }
         else if (it->is_number_unsigned()) {
            msg.set(lbdNames(it.key()), it->get<uint32_t>());
         }
         else if (it->is_number_float()) {
            msg.set(lbdNames(it.key()), it->get<double>());
         }
         else if (it->is_string()) {
            const auto& key = lbdNames(it.key());
            const auto& val = it->get<std::string>();

            switch (msg.get(key).getType()) {
            case capnp::DynamicValue::TEXT:
               msg.set(key, capnp::Text::Reader(val));
               break;

            case capnp::DynamicValue::DATA:
               if (val.empty()) {
                  msg.set(key, capnp::Data::Reader());
               }
               else {
                  const auto& data = convo::fromHexToStr(val);
                  if (data.length() == (val.length() / 2)) {
                     msg.set(key, capnp::Data::Reader((kj::byte*)data.data()
                        , data.size()));
                  }
                  else {
                     msg.set(key, capnp::Data::Reader((kj::byte*)val.data()
                        , val.size()));
                  }
               }
               break;

            case capnp::DynamicValue::ENUM: {
               const auto& enumValue = msg.get(key).as<capnp::DynamicEnum>();
               KJ_IF_MAYBE(enumerant, enumValue.getEnumerant()) {
                  enumerant = enumerant->getContainingEnum().getEnumerantByName(val);
                  msg.set(key, enumerant ? enumerant->getOrdinal() : 0);
               }
               else {
                  msg.set(key, 0);
               }
               break;
            }
            default: break;
            }
         }
         else if (it->is_null()) {
            msg.adopt(lbdNames(it.key()), capnp::Void());
         }
         else {
            result = false;
         }  // skip other types
      }
      return result;
   }
}
