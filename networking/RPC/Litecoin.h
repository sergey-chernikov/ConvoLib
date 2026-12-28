#ifndef __LITECOIN_RPC_H__
#define __LITECOIN_RPC_H__

#include <nlohmann/json.hpp>
#include "HttpRequests.h"


namespace convo {
   namespace RPC {

      struct LitecoinRPC : public RequestPOST
      {
         LitecoinRPC(const HostPort& endpoint, const std::string& accessToken
            , const std::string& method, const std::string& path = "/");
         std::string getData() const override;
         std::shared_ptr<HttpIn> mkRequest() const override;

         std::string method() const { return method_; }

      protected:
         nlohmann::json body_;
         bool  dump{ true };

      private:
         const std::string rpcVer_{ "2.0" };
         const std::string method_;
      };

      namespace Litecoin {
         struct GetBlockCount : public LitecoinRPC
         {
            GetBlockCount(const HostPort& rpc, const std::string& accessToken)
               : LitecoinRPC(rpc, accessToken, "getblockcount", {}) {
            }
         };

         struct LoadWallet : public LitecoinRPC
         {
            LoadWallet(const HostPort&, const std::string& accessToken
               , const std::string& name);
         };

         struct ListWallets : public LitecoinRPC
         {
            ListWallets(const HostPort& rpc, const std::string& accessToken)
               : LitecoinRPC(rpc, accessToken, "listwallets") {
            }
         };

         struct Wallet : public LitecoinRPC
         {
            Wallet(const HostPort& rpc, const std::string& accessToken
               , const std::string& method, const std::string& wallet)
               : LitecoinRPC(rpc, accessToken, method, "/wallet/" + wallet) {
            }
         };

         struct UnlockWallet : public Wallet
         {
            UnlockWallet(const HostPort&, const std::string& accessToken
               , const std::string& wallet, const std::string& passphrase
               , uint16_t nSec);
         };

         struct ListReceivedByAddress : public Wallet
         {
            ListReceivedByAddress(const HostPort&, const std::string& accessToken
               , const std::string& wallet, const std::string& addr = {}
            , uint32_t minConf = 0, bool incEmpty = true, bool incWO = true);
         };

         struct ListUnspent : public Wallet
         {
            ListUnspent(const HostPort&, const std::string& accessToken
               , const std::string& wallet, uint32_t minConf, uint32_t maxConf = 9999999
               , const std::vector<std::string>& addrs = {});
         };

         struct ValidateAddress : public LitecoinRPC
         {
            ValidateAddress(const HostPort&, const std::string& accessToken
               , const std::string& addr);
         };

         struct WalletBalances : public Wallet
         {
            WalletBalances(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet)
               : Wallet(rpc, accessToken, "getbalances", wallet) {
            }
         };

         struct ListLabels : public Wallet
         {
            ListLabels(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet)
               : Wallet(rpc, accessToken, "listlabels", wallet) {
            }
         };

         struct AddressesByLabel : public Wallet
         {
            AddressesByLabel(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const std::string& label);
         };

         struct NewAddress : public Wallet
         {
            NewAddress(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const std::string& label = {});
         };

         struct AddressInfo : public Wallet
         {
            AddressInfo(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const std::string& baseAddr);
         };

         struct ImportAddress : public Wallet
         {
            ImportAddress(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const std::string& addr
               , const std::string& label, bool rescan = false);
         };

         struct CreateRawTransaction : public Wallet
         {
            CreateRawTransaction(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const nlohmann::json& outputs
               , const nlohmann::json& inputs = nlohmann::json::array());
         };

         struct FundRawTransaction : public Wallet
         {
            FundRawTransaction(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const std::string& rawTX
               , const nlohmann::json& changeAddr = {}
            , bool incWatching = false);
         };

         struct DecodeRawTransaction : public Wallet
         {
            DecodeRawTransaction(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const std::string& rawTX);
         };

         struct SignRawTransaction : public Wallet
         {
            SignRawTransaction(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const std::string& rawTX);
         };

         struct GetTransaction : public Wallet
         {
            GetTransaction(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const std::string& txHash, bool incWO = true);
         };

         struct ConvertToPSBT : public Wallet
         {
            ConvertToPSBT(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const std::string& tx);
         };

         struct ProcessPSBT : public Wallet
         {
            ProcessPSBT(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const std::string& tx, bool sign = true);
         };

         struct UTXOupdPSBT : public Wallet
         {
            UTXOupdPSBT(const HostPort& rpc, const std::string& accessToken
               , const std::string& wallet, const std::string& tx);
         };

         struct SendRawTransaction : public LitecoinRPC
         {
            SendRawTransaction(const HostPort& rpc, const std::string& accessToken
               , const std::string& rawTX);
         };

         struct CreateMultiSig : public LitecoinRPC
         {
            CreateMultiSig(const HostPort& rpc, const std::string& accessToken
               , unsigned nReqd, const std::vector<std::string>& keys);
         };
      }  //namespace Litecoin
   }  //namespace RPC
}  //namespace convo

#endif
