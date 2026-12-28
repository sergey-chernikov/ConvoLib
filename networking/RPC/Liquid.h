#ifndef __LIQUID_RPC_H__
#define __LIQUID_RPC_H__

#include <nlohmann/json.hpp>
#include "HttpRequests.h"


namespace convo {
   namespace RPC {

      struct LiquidRPC : public RequestPOST
      {
         LiquidRPC(const HostPort& endpoint, const std::string& method
            , const std::string& path = "/");
         std::string getData() const override;
         std::shared_ptr<HttpIn> mkRequest() const override;

         std::string method() const { return method_; }

      protected:
         nlohmann::json body_;
         bool  dump{ true };

      private:
         const std::string rpcVer_{ "1.0" };
         const std::string method_;
      };

      namespace Liquid {

         struct GetBlockCount : public LiquidRPC
         {
            GetBlockCount(const HostPort& rpc)
               : LiquidRPC(rpc, "getblockcount", {}) {
            }
         };

         struct LoadWallet : public LiquidRPC
         {
            LoadWallet(const HostPort&, const std::string& name);
         };

         struct ListWallets : public LiquidRPC
         {
            ListWallets(const HostPort& rpc) : LiquidRPC(rpc, "listwallets") {}
         };

         struct Wallet : public LiquidRPC
         {
            Wallet(const HostPort& rpc, const std::string& method
               , const std::string& wallet)
               : LiquidRPC(rpc, method, "/wallet/" + wallet) {
            }
         };

         struct UnlockWallet : public Wallet
         {
            UnlockWallet(const HostPort&, const std::string& wallet
               , const std::string& passphrase, uint16_t nSec);
         };

         struct ListReceivedByAddress : public Wallet
         {
            ListReceivedByAddress(const HostPort&, const std::string& wallet
               , const std::string& addr = {}, uint32_t minConf = 0
               , bool incEmpty = true, bool incWO = true);
         };

         struct ListUnspent : public Wallet
         {
            ListUnspent(const HostPort&, const std::string& wallet
               , uint32_t minConf, uint32_t maxConf = 9999999, const std::vector<
               std::string>& addrs = {});
         };

         struct ValidateAddress : public LiquidRPC
         {
            ValidateAddress(const HostPort&, const std::string& addr);
         };

         struct WalletBalances : public Wallet
         {
            WalletBalances(const HostPort& rpc, const std::string& wallet)
               : Wallet(rpc, "getbalances", wallet) {
            }
         };

         struct ListLabels : public Wallet
         {
            ListLabels(const HostPort& rpc, const std::string& wallet)
               : Wallet(rpc, "listlabels", wallet) {
            }
         };

         struct AddressesByLabel : public Wallet
         {
            AddressesByLabel(const HostPort& rpc, const std::string& wallet
               , const std::string& label);
         };

         struct NewAddress : public Wallet
         {
            NewAddress(const HostPort& rpc, const std::string& wallet
               , const std::string& label = {});
         };

         struct AddressInfo : public Wallet
         {
            AddressInfo(const HostPort& rpc, const std::string& wallet
               , const std::string& baseAddr);
         };

         struct DumpBlindingKey : public Wallet
         {
            DumpBlindingKey(const HostPort& rpc, const std::string& wallet
               , const std::string& baseAddr);
         };

         struct ImportBlindingKey : public Wallet
         {
            ImportBlindingKey(const HostPort& rpc, const std::string& wallet
               , const std::string& addr, const std::string& blindKey);
         };

         struct ImportAddress : public Wallet
         {
            ImportAddress(const HostPort& rpc, const std::string& wallet
               , const std::string& addr, const std::string& label, bool p2sh = false
               , bool rescan = false);
         };

         struct CreateRawTransaction : public Wallet
         {
            CreateRawTransaction(const HostPort& rpc, const std::string& wallet
               , const nlohmann::json& outputs, const nlohmann::json& inputs = nlohmann::json::array());
         };

         struct FundRawTransaction : public Wallet
         {
            FundRawTransaction(const HostPort& rpc, const std::string& wallet
               , const std::string& rawTX, const nlohmann::json& changeAddr = {}
            , bool incWatching = false);
         };

         struct DecodeRawTransaction : public Wallet
         {
            DecodeRawTransaction(const HostPort& rpc, const std::string& wallet
               , const std::string& rawTX);
         };

         struct BlindRawTransaction : public Wallet
         {
            BlindRawTransaction(const HostPort& rpc, const std::string& wallet
               , const std::string& rawTX);
         };

         struct SignRawTransaction : public Wallet
         {
            SignRawTransaction(const HostPort& rpc, const std::string& wallet
               , const std::string& rawTX);
         };

         struct GetTransaction : public Wallet
         {
            GetTransaction(const HostPort& rpc, const std::string& wallet
               , const std::string& txHash, bool incWO = true);
         };

         struct ConvertToPSBT : public Wallet
         {
            ConvertToPSBT(const HostPort& rpc, const std::string& wallet
               , const std::string& tx);
         };

         struct ProcessPSBT : public Wallet
         {
            ProcessPSBT(const HostPort& rpc, const std::string& wallet
               , const std::string& tx, bool sign = true);
         };

         struct UTXOupdPSBT : public Wallet
         {
            UTXOupdPSBT(const HostPort& rpc, const std::string& wallet
               , const std::string& tx);
         };

         struct SendRawTransaction : public LiquidRPC
         {
            SendRawTransaction(const HostPort& rpc, const std::string& rawTX);
         };

         struct CreateMultiSig : public LiquidRPC
         {
            CreateMultiSig(const HostPort& rpc, unsigned nReqd
               , const std::vector<std::string>& keys);
         };

         struct CreateBlindedAddress : public LiquidRPC
         {
            CreateBlindedAddress(const HostPort& rpc, const std::string& addr
               , const std::string& confKey);
         };

         struct GetZMQnotifs : public LiquidRPC
         {
            GetZMQnotifs(const HostPort& rpc)
               : LiquidRPC(rpc, "getzmqnotifications") {
            }
         };
      }  //namespace Liquid
   }  //namespace RPC
}  //namespace convo

#endif
