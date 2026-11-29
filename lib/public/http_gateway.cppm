export module vifo.http_gateway;

export import djson;
export import kcurl;

import klib.log;

export namespace vifo {
namespace http = kcurl::http;

class HttpGateway {
  public:
	[[nodiscard]] auto get_string(http::Request request, http::Query secret) const -> http::Result<std::string>;
	[[nodiscard]] auto get_json(http::Request request, http::Query secret) const -> http::Result<dj::Json>;

  private:
	klib::log::Typed<HttpGateway> m_log{};
};
} // namespace vifo
