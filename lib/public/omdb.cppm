export module vifo.omdb;

export import djson;
export import kcurl;
export import klib.core;

export namespace vifo {

namespace http {
using kcurl::http::Result;
} // namespace http

namespace omdb {
struct Movie {
	void serialize_to(std::string& out) const;

	std::string title{};
	int year{};
	std::string imdb_id{};
	std::string plot{};
};

struct Episode {
	void serialize_to(std::string& out) const;

	int number{};
	std::string title{};
	std::string imdb_id{};
	std::string plot{};
};

struct Season {
	void serialize_to(std::string& out) const;

	int number{};
	std::string title{};
	std::vector<Episode> episodes{};
};

struct Series {
	void serialize_to(std::string& out) const;

	std::string title{};
	int year{};
	std::string imdb_id{};
	std::string plot{};
	int total_seasons{};
};

enum class Curl : std::int8_t {
	/// \brief IService owns curl initialization/shutdown.
	Internal,
	/// \brief IService does not own curl initialization/shutdown.
	External,
};

using GetApiToken = std::move_only_function<std::string_view()>;

class IService : public klib::Polymorphic {
  public:
	[[nodiscard]] static auto create(GetApiToken get_api_token, Curl curl = Curl::Internal)
		-> std::unique_ptr<IService>;

	[[nodiscard]] virtual auto search_generic(std::string_view title) const -> http::Result<dj::Json> = 0;
	[[nodiscard]] virtual auto search_movie(std::string_view title) const -> http::Result<Movie> = 0;
	[[nodiscard]] virtual auto search_episode(std::string_view series_title, int season, int episode) const
		-> http::Result<Episode> = 0;
	[[nodiscard]] virtual auto search_season(std::string_view title, int season) const -> http::Result<Season> = 0;
	[[nodiscard]] virtual auto search_series(std::string_view title) const -> http::Result<Series> = 0;
};
} // namespace omdb

void from_json(dj::Json const& json, omdb::Movie& out);
void from_json(dj::Json const& json, omdb::Episode& out);
void from_json(dj::Json const& json, omdb::Season& out);
void from_json(dj::Json const& json, omdb::Series& out);
} // namespace vifo

namespace vifo::omdb {
class Database {
  public:
	explicit Database(GetApiToken get_api_token, Curl curl = Curl::Internal);

  private:
	std::unique_ptr<IService> m_service{};
};
} // namespace vifo::omdb
