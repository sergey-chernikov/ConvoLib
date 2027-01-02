#ifndef __BITCOIN_RPC_H__
#define __BITCOIN_RPC_H__

#include <nlohmann/json.hpp>
#include "base/SerDeser.h"
#include "HttpRequests.h"


namespace convo {
   namespace RPC {

      struct BitcoinRPC : public RequestPOST
      {
         BitcoinRPC(const HostPort& endpoint, const std::string& method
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

      namespace Bitcoin {

         struct GetBlockCount : public BitcoinRPC
         {
            GetBlockCount(const HostPort& rpc)
               : BitcoinRPC(rpc, "getblockcount", {}) {
            }
         };

         struct LoadWallet : public BitcoinRPC
         {
            LoadWallet(const HostPort&, const std::string& name);
         };

         struct ListWallets : public BitcoinRPC
         {
            ListWallets(const HostPort& rpc) : BitcoinRPC(rpc, "listwallets") {}
         };

         struct ValidateAddress : public BitcoinRPC
         {
            ValidateAddress(const HostPort&, const std::string& addr);
         };

         struct SendRawTransaction : public BitcoinRPC
         {
            SendRawTransaction(const HostPort& rpc, const std::string& rawTX);
         };

         struct CreateMultiSig : public BitcoinRPC
         {
            CreateMultiSig(const HostPort& rpc, unsigned nReqd
               , const std::vector<std::string>& keys);
         };

         struct ListTransactions : public BitcoinRPC
         {
            ListTransactions(const HostPort& rpc, unsigned skip = 0
               , unsigned count = 9999);
         };

         struct SetLabel : public BitcoinRPC
         {
            SetLabel(const HostPort& rpc, const std::string& address
               , const std::string& label);
         };

         struct Wallet : public BitcoinRPC
         {
            Wallet(const HostPort& rpc, const std::string& method
               , const std::string& wallet)
               : BitcoinRPC(rpc, method, "/wallet/" + wallet) {
            }
         };

         struct UnlockWallet : public Wallet
         {
            UnlockWallet(const HostPort&, const std::string& wallet, const std::string& passphrase
               , uint16_t nSec);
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
               , const std::vector<std::string>& addrs, uint32_t minConf = 0
               , uint32_t maxConf = 9999999);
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
               , const std::string& type = "bech32", const std::string& label = {});
         };

         struct AddressInfo : public Wallet
         {
            AddressInfo(const HostPort& rpc, const std::string& wallet
               , const std::string& baseAddr);
         };

         struct ImportAddress : public Wallet
         {
            ImportAddress(const HostPort& rpc, const std::string& wallet
               , const std::string& addr, const std::string& label = {});
         };

         struct CreateRawTransaction : public Wallet
         {
            CreateRawTransaction(const HostPort& rpc, const std::string& wallet
               , const nlohmann::json& outputs, const nlohmann::json& inputs = nlohmann::json::array());
         };

         struct FundRawTransaction : public Wallet
         {
            FundRawTransaction(const HostPort& rpc, const std::string& wallet
               , const std::string& rawTX, const std::string& changeAddr = {}
            , bool incWatching = false);
         };

         struct DecodeRawTransaction : public BitcoinRPC
         {
            DecodeRawTransaction(const HostPort& rpc, const std::string&);
         };

         struct EstimateSmartFee : public BitcoinRPC
         {
            EstimateSmartFee(const HostPort& rpc, unsigned nbConf
               , const std::string& mode = "unset");
         };

         struct SignRawTransaction : public Wallet
         {
            SignRawTransaction(const HostPort& rpc, const std::string& wallet
               , const std::string& rawTX);
         };

         struct GetTransaction : public Wallet
         {
            GetTransaction(const HostPort& rpc, const std::string& wallet
               , const std::string& txId, bool incWO = true);
         };

         struct GetRawTransaction : public BitcoinRPC
         {
            GetRawTransaction(const HostPort& rpc, const std::string& txId
               , unsigned verbosity = 0);
         };

         struct ConvertToPSBT : public Wallet
         {
            ConvertToPSBT(const HostPort& rpc, const std::string& wallet
               , const std::string& tx);
         };

         struct ProcessPSBT : public Wallet
         {
            ProcessPSBT(const HostPort& rpc, const std::string& wallet, const std::string& tx
               , bool sign = true);
         };

         struct UTXOupdPSBT : public Wallet
         {
            UTXOupdPSBT(const HostPort& rpc, const std::string& wallet, const std::string& tx);
         };

      }
   }  //namespace RPC
}  //namespace convo

#endif
