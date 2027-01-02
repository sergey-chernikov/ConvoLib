#include "Bitcoin.h"
#include <atomic>
#include <format>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace convo::RPC;
using namespace convo::RPC::Bitcoin;

namespace convo {
   namespace RPC {
      namespace Bitcoin {
         static std::atomic_uint32_t seqNo{ 0 };
      }
   }
}

BitcoinRPC::BitcoinRPC(const HostPort& endpoint, const std::string& method
   , const std::string& path)
   : RequestPOST("http://" + endpoint.host + ":" + endpoint.port + path
      , { {"content-type", "text/plain;"} })
   , method_{method}
{
   body_ = { {"jsonrpc", rpcVer_}, {"id", std::format("bs_{:07}", ++seqNo)}
         , {"method", method}, {"params", json::array()} };
}

std::string BitcoinRPC::getData() const
{
   return body_.dump();
}

std::shared_ptr<convo::HttpIn> BitcoinRPC::mkRequest() const
{
   const auto& result = std::make_shared<convo::InHttpPost>();
   result->url = url_;
   result->headers = headers_;
   result->data = getData();
   result->dumpResponse = dump ? DumpOptions::Text : DumpOptions::NoDump;
   result->dumpRequest = dump ? DumpOptions::Text : DumpOptions::NoDump;
   return result;
}

LoadWallet::LoadWallet(const HostPort& rpc, const std::string& name)
   : BitcoinRPC(rpc, "loadwallet")
{
   body_["params"] = json::array({ name });
}

UnlockWallet::UnlockWallet(const HostPort& rpc, const std::string& wallet
   , const std::string& passphrase, uint16_t nSec)
   : Wallet(rpc, "walletpassphrase", wallet)
{
   body_["params"] = json::array({ passphrase, nSec });
   dump = false;
}

ListReceivedByAddress::ListReceivedByAddress(const HostPort& rpc
   , const std::string& wallet, const std::string& addr, uint32_t minConf
   , bool incEmpty, bool incWO)
   : Wallet(rpc, "listreceivedbyaddress", wallet)
{
   json params = json::array({ minConf, incEmpty, incWO });
   if (!addr.empty()) {
      params.push_back(addr);
   }
   body_["params"] = params;
}

ListUnspent::ListUnspent(const HostPort& rpc, const std::string& wallet
   , const std::vector<std::string>& addrs, uint32_t minConf, uint32_t maxConf)
   : Wallet(rpc, "listunspent", wallet)
{
   json jsonAddrs = json::array();
   for (const auto& addr : addrs) {
      jsonAddrs.push_back(addr);
   }
   body_["params"] = json::array({minConf, maxConf, jsonAddrs});
}

ValidateAddress::ValidateAddress(const HostPort& rpc, const std::string& addr)
   : BitcoinRPC(rpc, "validateaddress")
{
   body_["params"] = json::array({ addr });
}

AddressesByLabel::AddressesByLabel(const HostPort& rpc, const std::string& wallet
   , const std::string& label)
   : Wallet(rpc, "getaddressesbylabel", wallet)
{
   body_["params"] = json::array({ label });
}

NewAddress::NewAddress(const HostPort& rpc, const std::string& wallet
   , const std::string& type, const std::string& label)
   : Wallet(rpc, "getnewaddress", wallet)
{
   body_["params"] = json::array({ label, type});
}

AddressInfo::AddressInfo(const HostPort& rpc, const std::string& wallet
   , const std::string& baseAddr)
   : Wallet(rpc, "getaddressinfo", wallet)
{
   body_["params"] = json::array({ baseAddr });
}

ImportAddress::ImportAddress(const HostPort& rpc, const std::string& wallet
   , const std::string& addr, const std::string& label)
   : Wallet(rpc, "importaddress", wallet)
{
   body_["params"] = json::array({ addr, label });
}

EstimateSmartFee::EstimateSmartFee(const HostPort& rpc, unsigned nbConf
   , const std::string& mode)
   : BitcoinRPC(rpc, "estimatesmartfee")
{
   body_["params"] = json::array({ nbConf, mode });
}

CreateRawTransaction::CreateRawTransaction(const HostPort& rpc, const std::string& wallet
   , const json& outputs, const json& inputs)
   : Wallet(rpc, "createrawtransaction", wallet)
{
   body_["params"] = json::array({ inputs, outputs });
}

FundRawTransaction::FundRawTransaction(const HostPort& rpc, const std::string& wallet
   , const std::string& rawTX, const std::string& changeAddr, bool incWatching)
   : Wallet(rpc, "fundrawtransaction", wallet)
{
   json options{ {"includeWatching", incWatching}};
   if (!changeAddr.empty()) {
      options["changeAddress"] = changeAddr;
   }
   body_["params"] = json::array({ rawTX, options });
}

GetRawTransaction::GetRawTransaction(const HostPort& rpc, const std::string& txId
   , unsigned verbosity)
   : BitcoinRPC(rpc, "getrawtransaction")
{
   body_["params"] = json::array({ txId, verbosity });
}

DecodeRawTransaction::DecodeRawTransaction(const HostPort& rpc
   , const std::string& rawTX)
   : BitcoinRPC(rpc, "decoderawtransaction")
{
   body_["params"] = json::array({ rawTX }); //skip isWitness for now to allow heuristics to work
}

SignRawTransaction::SignRawTransaction(const HostPort& rpc, const std::string& wallet
   , const std::string& rawTX)
   : Wallet(rpc, "signrawtransactionwithwallet", wallet)
{
   body_["params"] = json::array({ rawTX });
}

GetTransaction::GetTransaction(const HostPort& rpc, const std::string& wallet
   , const std::string& txHash, bool incWO)
   : Wallet(rpc, "gettransaction", wallet)
{
   body_["params"] = json::array({ txHash, incWO });
   dump = false;
}

ConvertToPSBT::ConvertToPSBT(const HostPort& rpc, const std::string& wallet
   , const std::string& tx)
   : Wallet(rpc, "converttopsbt", wallet)
{
   body_["params"] = json::array({ tx });
}

ProcessPSBT::ProcessPSBT(const HostPort& rpc, const std::string& wallet
   , const std::string& tx, bool sign)
   : Wallet(rpc, "walletprocesspsbt", wallet)
{
   body_["params"] = json::array({ tx, sign });
}

UTXOupdPSBT::UTXOupdPSBT(const HostPort& rpc, const std::string& wallet
   , const std::string& tx)
   : Wallet(rpc, "utxoupdatepsbt", wallet)
{
   body_["params"] = json::array({ tx });
}

SendRawTransaction::SendRawTransaction(const HostPort& rpc
   , const std::string& rawTX)
   : BitcoinRPC(rpc, "sendrawtransaction")
{
   body_["params"] = json::array({ rawTX });
}

CreateMultiSig::CreateMultiSig(const HostPort& rpc, unsigned nReqd
   , const std::vector<std::string>& keys)
   : BitcoinRPC(rpc, "createmultisig")
{
   json jsonKeys = json::array();
   for (const auto& key : keys) {
      jsonKeys.push_back(key);
   }
   body_["params"] = json::array({ nReqd, jsonKeys });
}

ListTransactions::ListTransactions(const HostPort& rpc, unsigned skip
   , unsigned count)
: BitcoinRPC(rpc, "listtransactions")
{
   body_["params"] = nlohmann::json::array({ "*", count, skip, true });
}

SetLabel::SetLabel(const HostPort& rpc, const std::string& address
   , const std::string& label)
   : BitcoinRPC(rpc, "setlabel")
{
   body_["params"] = nlohmann::json::array({ address, label });
}