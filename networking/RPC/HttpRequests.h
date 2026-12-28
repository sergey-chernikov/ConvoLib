#ifndef __HTTP_REQUESTS_H__
#define __HTTP_REQUESTS_H__

#include <map>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>
#include "WorkQueue/HttpWorker.h"

namespace convo {

   struct HostPort
   {
      std::string host;
      std::string port;

      bool empty() const { return (host.empty() && port.empty()); }
   };

   class HttpRequest
   {
   public:
      HttpRequest(const std::string& url, const HttpHeaders&, const HttpParams&
         , const std::string& data);

      HttpHeaders getHeaders() const { return headers_; }
      bool addHeader(const std::string& key, const std::string& value);
      void addHeaders(const HttpHeaders&);
      void removeHeader(const std::string& key);
      void modifyHeader(const std::string& key, const std::string& value);

      HttpParams params() const { return params_; }
      void setParams(const HttpParams& params) { params_ = params; }

      virtual std::string getData() const { return data_; }
      virtual void setData(const std::string& data) { data_ = data; }
      virtual void setData(const nlohmann::json& data) { data_ = data.dump(); }

      virtual std::string getUrl() const { return url_; }
      std::string getPath() const;

      virtual std::shared_ptr<HttpIn> mkRequest() const = 0;

   protected:
      static std::string urlEncode(const std::string&);
      static std::string formUrlEncoded(const convo::HttpParams&);

   protected:
      const std::string url_;
      HttpHeaders headers_;
      HttpParams  params_;
      std::string data_;
   };


   class RequestGET : public HttpRequest
   {
   public:
      RequestGET(const std::string& url, const HttpHeaders& hdr = {}
         , const HttpParams& params = {})
         : HttpRequest(url, hdr, params, {}) {}

      std::shared_ptr<HttpIn> mkRequest() const override;
      std::string getUrl() const override;
   };

   class RequestPOST : public HttpRequest
   {
   public:
      RequestPOST(const std::string& url, const HttpHeaders& hdr = {}
         , const HttpParams& params = {}, const std::string& data = {})
         : HttpRequest(url, hdr, params, data) {}

      std::shared_ptr<HttpIn> mkRequest() const override;
   };

   class RequestPUT : public HttpRequest
   {
   public:
      RequestPUT(const std::string& url, const HttpHeaders& hdr = {}
         , const HttpParams& params = {}, const std::string& data = {})
         : HttpRequest(url, hdr, params, data) {}

      std::shared_ptr<HttpIn> mkRequest() const override;
   };

   class RequestDEL : public HttpRequest
   {
   public:
      RequestDEL(const std::string& url, const HttpHeaders& hdr = {}
         , const HttpParams& params = {}, const std::string& data = {})
         : HttpRequest(url, hdr, params, data) {}

      std::shared_ptr<HttpIn> mkRequest() const override;
   };

}  //namespace convo

#endif
