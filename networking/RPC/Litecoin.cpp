#include "Litecoin.h"
#include <atomic>
#include <format>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace convo::RPC;
using namespace convo::RPC::Litecoin;

namespace convo {
   namespace RPC {
      namespace Litecoin {
         static std::atomic_uint32_t seqNo{ 0 };
      }
   }
}

LitecoinRPC::LitecoinRPC(const HostPort& endpoint, const std::string& accessToken
   , const std::string& method, const std::string& path)
   : RequestPOST("http://" + endpoint.host + ":" + endpoint.port + path
      , { {"Authorization", "Basic " + accessToken}
      , {"Content-Type", "application/json"}})
   , method_{method}
{
   body_ = { {"jsonrpc", rpcVer_}, {"id", std::format("bs_{:07}", ++seqNo)}
         , {"method", method}, {"params", json::array()} };
}

std::string LitecoinRPC::getData() const
{
   return body_.dump();
}

std::shared_ptr<convo::HttpIn> LitecoinRPC::mkRequest() const
{
   const auto& result = std::make_shared<convo::InHttpPost>();
   result->url = url_;
   result->headers = headers_;
   result->data = getData();
   result->dumpResponse = dump ? DumpOptions::Text : DumpOptions::NoDump;
   result->dumpRequest = dump ? DumpOptions::Text : DumpOptions::NoDump;
   return result;
}

LoadWallet::LoadWallet(const HostPort& rpc, const std::string& accessToken
   , const std::string& name)
   : LitecoinRPC(rpc, accessToken, "loadwallet")
{
   body_["params"] = json::array({ name });
}

UnlockWallet::UnlockWallet(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& passphrase, uint16_t nSec)
   : Wallet(rpc, accessToken, "walletpassphrase", wallet)
{
   body_["params"] = json::array({ passphrase, nSec });
   dump = false;
}

ListReceivedByAddress::ListReceivedByAddress(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& addr, uint32_t minConf
   , bool incEmpty, bool incWO)
   : Wallet(rpc, accessToken, "listreceivedbyaddress", wallet)
{
   json params = json::array({ minConf, incEmpty, incWO });
   if (!addr.empty()) {
      params.push_back(addr);
   }
   body_["params"] = params;
}

ListUnspent::ListUnspent(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, uint32_t minConf, uint32_t maxConf
   , const std::vector<std::string>& addrs)
   : Wallet(rpc, accessToken, "listunspent", wallet)
{
   json jsonAddrs = json::array();
   for (const auto& addr : addrs) {
      jsonAddrs.push_back(addr);
   }
   body_["params"] = json::array({minConf, maxConf, jsonAddrs});
}

ValidateAddress::ValidateAddress(const HostPort& rpc, const std::string& accessToken
   , const std::string& addr)
   : LitecoinRPC(rpc, accessToken, "validateaddress")
{
   body_["params"] = json::array({ addr });
}

AddressesByLabel::AddressesByLabel(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& label)
   : Wallet(rpc, accessToken, "getaddressesbylabel", wallet)
{
   body_["params"] = json::array({ label });
}

NewAddress::NewAddress(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& label)
   : Wallet(rpc, accessToken, "getnewaddress", wallet)
{
   body_["params"] = label.empty() ? json::array() : json::array({ label });
}

AddressInfo::AddressInfo(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& baseAddr)
   : Wallet(rpc, accessToken, "getaddressinfo", wallet)
{
   body_["params"] = json::array({ baseAddr });
}

ImportAddress::ImportAddress(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& addr, const std::string& label
   , bool rescan)
   : Wallet(rpc, accessToken, "importaddress", wallet)
{
   body_["params"] = json::array({ addr, label, rescan });
}

CreateRawTransaction::CreateRawTransaction(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const json& outputs, const json& inputs)
   : Wallet(rpc, accessToken, "createrawtransaction", wallet)
{
   body_["params"] = json::array({ inputs, outputs });
}

FundRawTransaction::FundRawTransaction(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& rawTX
   , const json& changeAddr, bool incWatching)
   : Wallet(rpc, accessToken, "fundrawtransaction", wallet)
{
   json options;
   if (!changeAddr.empty()) {
      options["changeAddress"] = changeAddr;
   }
   if (incWatching) {
      options["includeWatching"] = true;
   }
   body_["params"] = json::array({ rawTX, options });
}

DecodeRawTransaction::DecodeRawTransaction(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& rawTX)
   : Wallet(rpc, accessToken, "decoderawtransaction", wallet)
{
   body_["params"] = json::array({ rawTX });
}

SignRawTransaction::SignRawTransaction(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& rawTX)
   : Wallet(rpc, accessToken, "signrawtransactionwithwallet", wallet)
{
   body_["params"] = json::array({ rawTX });
}

GetTransaction::GetTransaction(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& txHash, bool incWO)
   : Wallet(rpc, accessToken, "gettransaction", wallet)
{
   body_["params"] = json::array({ txHash, incWO });
   dump = false;
}

ConvertToPSBT::ConvertToPSBT(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& tx)
   : Wallet(rpc, accessToken, "converttopsbt", wallet)
{
   body_["params"] = json::array({ tx });
}

ProcessPSBT::ProcessPSBT(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& tx, bool sign)
   : Wallet(rpc, accessToken, "walletprocesspsbt", wallet)
{
   body_["params"] = json::array({ tx, sign });
}

UTXOupdPSBT::UTXOupdPSBT(const HostPort& rpc, const std::string& accessToken
   , const std::string& wallet, const std::string& tx)
   : Wallet(rpc, accessToken, "utxoupdatepsbt", wallet)
{
   body_["params"] = json::array({ tx });
}

SendRawTransaction::SendRawTransaction(const HostPort& rpc, const std::string& accessToken
   , const std::string& rawTX)
   : LitecoinRPC(rpc, accessToken, "sendrawtransaction")
{
   body_["params"] = json::array({ rawTX });
}

CreateMultiSig::CreateMultiSig(const HostPort& rpc, const std::string& accessToken
   , unsigned nReqd, const std::vector<std::string>& keys)
   : LitecoinRPC(rpc, accessToken, "createmultisig")
{
   json jsonKeys = json::array();
   for (const auto& key : keys) {
      jsonKeys.push_back(key);
   }
   body_["params"] = json::array({ nReqd, jsonKeys });
}
