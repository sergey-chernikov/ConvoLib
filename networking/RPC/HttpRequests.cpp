#include "HttpRequests.h"
#include <iomanip>
#include <sstream>

using namespace convo;

HttpRequest::HttpRequest(const std::string& url, const HttpHeaders& headers
   , const HttpParams& params, const std::string& data)
   : headers_(headers), params_(params), data_(data), url_(url)
{}

bool HttpRequest::addHeader(const std::string& key, const std::string& value)
{
   const auto& [it, added] = headers_.insert({ key, value });
   return added;
}

void HttpRequest::addHeaders(const HttpHeaders& hdr)
{
   headers_.insert(hdr.cbegin(), hdr.cend());
}

void HttpRequest::removeHeader(const std::string& key)
{
   headers_.erase(key);
}

void HttpRequest::modifyHeader(const std::string& key, const std::string& value)
{
   headers_[key] = value;
}

std::string HttpRequest::getPath() const
{
   if (url_.empty()) {
      return {};
   }
   if (url_[0] == '/') {
      return url_;
   }
   const auto& itProto = url_.find("://");
   auto host = url_;
   if (itProto != std::string::npos) {
      host = url_.substr(itProto + 3);
   }
   const auto itSlash = host.find('/');
   if (itSlash == std::string::npos) {
      return {};
   }
   return host.substr(itSlash);
}

#include <curl/curl.h>

std::string HttpRequest::formUrlEncoded(const convo::HttpParams& p)
{
   if (p.empty()) {
      return {};
   }
   auto curl = curl_easy_init();
   std::string result;
   for (const auto& pair : p) {
      if (pair.first.empty()) {
         continue;
      }
      const auto key = curl_easy_escape(curl, pair.first.c_str(), pair.first.length());
      const auto val = curl_easy_escape(curl, pair.second.c_str(), pair.second.length());
      result += key + std::string{ "=" } + std::string{ val } + "&";
      curl_free(key), curl_free(val);
   }
   if (!result.empty()) {
      result.pop_back();
   }
   curl_easy_cleanup(curl);
   return result;
}

std::string HttpRequest::urlEncode(const std::string& value)
{  //poor performance - maybe use similar method from curl
   std::ostringstream escaped;
   escaped.fill('0');
   escaped << std::hex;

   for (const auto c : value) {
      if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
         escaped << c;
      } else {
         escaped << '%' << std::setw(2) << int((unsigned char)c);
      }
   }
   return escaped.str();
}

std::shared_ptr<HttpIn> RequestGET::mkRequest() const
{
   const auto& inHttp = std::make_shared<InHttpGet>();
   inHttp->url = url_;
   inHttp->headers = headers_;
   inHttp->params = params_;
   return inHttp;
}

std::string RequestGET::getUrl() const
{
   auto url = url_;
   if (!params_.empty()) {
      url.append("?");
      for (const auto& p : params_) {
         url.append(p.first + "=");
         url.append(urlEncode(p.second) + "&");
      }
      url.pop_back();
   }
   return url;
}

std::shared_ptr<HttpIn> RequestPOST::mkRequest() const
{
   const auto& inHttp = std::make_shared<InHttpPost>();
   inHttp->url = url_;
   inHttp->headers = headers_;
   inHttp->data = data_;
   inHttp->params = params_;
   return inHttp;
}

std::shared_ptr<HttpIn> RequestPUT::mkRequest() const
{
   const auto& inHttp = std::make_shared<InHttpPut>();
   inHttp->url = url_;
   inHttp->headers = headers_;
   inHttp->data = data_;
   inHttp->params = params_;
   return inHttp;
}

std::shared_ptr<HttpIn> RequestDEL::mkRequest() const
{
   const auto& inHttp = std::make_shared<InHttpDelete>();
   inHttp->url = url_;
   inHttp->headers = headers_;
   inHttp->data = data_;
   inHttp->params = params_;
   return inHttp;
}
