module vifo.omdb;

import vifo.http_gateway;

namespace vifo::omdb {
namespace http = kcurl::http;

namespace {
constexpr auto url_v = std::string_view{"http://www.omdbapi.com/"};

enum class Type : std::int8_t { Movie, Series, Episode, COUNT_ };
auto const type_name_map = klib::EnumNameMap<Type>{
	{Type::Movie, "movie"},
	{Type::Series, "series"},
	{Type::Episode, "episode"},
};

namespace key {
constexpr auto apikey_v = std::string_view{"apikey"};
constexpr auto type_v = std::string_view{"type"};
constexpr auto title_v = std::string_view{"t"};
constexpr auto season_v = std::string_view{"Season"};
constexpr auto episode_v = std::string_view{"Episode"};
constexpr auto year_v = std::string_view{"y"};
constexpr auto imdb_id_v = std::string_view{"i"};
} // namespace key

[[nodiscard]] constexpr auto is_imdb_id(std::string_view query) {
	if (!query.starts_with("tt")) {
		return false;
	}
	query.remove_prefix(2);
	while (!query.empty()) {
		auto const front = query.front();
		if (front < '0' || front > '9') {
			return false;
		}
		query.remove_prefix(1);
	}
	return true;
}

struct RequestBuilder {
	auto add_query(std::string_view const key, std::string value) -> RequestBuilder& {
		if (!value.empty()) {
			request.queries.push_back(http::Query{.key = std::string{key}, .value = std::move(value)});
		}
		return *this;
	}

	auto add_type(std::string_view const type) -> RequestBuilder& {
		if (type.empty()) {
			return *this;
		}
		return add_query(key::type_v, std::string{type});
	}

	auto add_season(std::optional<int> const season) -> RequestBuilder& {
		if (!season) {
			return *this;
		}
		return add_query(key::season_v, std::format("{}", *season));
	}

	auto add_episode(std::optional<int> const episode) -> RequestBuilder& {
		if (!episode) {
			return *this;
		}
		return add_query(key::episode_v, std::format("{}", *episode));
	}

	auto add_year(std::optional<int> const year) -> RequestBuilder& {
		if (!year) {
			return *this;
		}
		return add_query(key::year_v, std::format("{}", *year));
	}

	auto add_title_or_imdb_id(std::string_view const query) -> RequestBuilder& {
		if (query.empty()) {
			return *this;
		}

		if (is_imdb_id(query)) {
			return add_query(key::imdb_id_v, std::string{query});
		}
		return add_query(key::title_v, std::string{query});
	}

	auto build() -> http::Request { return std::move(request); }

	http::Request request{.base_url = std::string{url_v}};
};

[[nodiscard]] auto validate_response(http::Response<dj::Json> response) -> http::Result<dj::Json> {
	auto const& json = response.payload;
	auto const& omdb_response = json["Response"];
	if (omdb_response.as_string_view() == "False") {
		return std::unexpected{response.rewrap_as_error(json["Error"].as_string_view())};
	}
	return std::move(response);
}

template <typename T>
[[nodiscard]] auto to_type(http::Response<dj::Json> const& response) -> http::Response<T> {
	auto ret = T{};
	from_json(response.payload, ret);
	return response.rewrap_as(std::move(ret));
}

class Service : public IService {
  public:
	explicit Service(std::string api_token, Curl const curl) : m_api_token(std::move(api_token)) {
		if (curl == Curl::Internal) {
			m_curl.emplace();
		}
	}

  private:
	struct Search {
		std::string_view query{};
		std::optional<int> season{};
		std::optional<int> episode{};
		std::optional<int> year{};
	};

	[[nodiscard]] static auto build_request(Search const& search, std::string_view type) -> kcurl::http::Request {
		return RequestBuilder{}
			.add_type(type)
			.add_title_or_imdb_id(search.query)
			.add_season(search.season)
			.add_episode(search.episode)
			.add_year(search.year)
			.build();
	}

	[[nodiscard]] auto search_generic(std::string_view const query, std::optional<int> const year) const
		-> http::Result<dj::Json> final {
		auto const search = Search{.query = query, .year = year};
		return perform_search(search, {});
	}

	[[nodiscard]] auto search_movie(std::string_view const query, std::optional<int> const year) const
		-> http::Result<Movie> final {
		auto const search = Search{.query = query, .year = year};
		return perform_search(search, type_name_map.to_name(Type::Movie)).transform(&to_type<Movie>);
	}

	[[nodiscard]] auto search_episode(std::string_view const query,
									  int const season,
									  int const episode,
									  std::optional<int> const year) const -> http::Result<Episode> final {
		auto const search = Search{.query = query, .season = season, .episode = episode, .year = year};
		return perform_search(search, type_name_map.to_name(Type::Episode)).transform(&to_type<Episode>);
	}

	[[nodiscard]] auto search_season(std::string_view const query,
									 int const season,
									 std::optional<int> const year) const -> http::Result<Season> final {
		auto const search = Search{.query = query, .season = season, .year = year};
		return perform_search(search, type_name_map.to_name(Type::Series)).transform(&to_type<Season>);
	}

	[[nodiscard]] auto search_series(std::string_view const query, std::optional<int> const year) const
		-> http::Result<Series> final {
		auto const search = Search{.query = query, .year = year};
		return perform_search(search, type_name_map.to_name(Type::Series)).transform(&to_type<Series>);
	}

	[[nodiscard]] auto create_secret() const -> http::Query {
		return http::Query{
			.key = std::string{key::apikey_v},
			.value = m_api_token,
		};
	}

	[[nodiscard]] auto perform_search(Search const& query, std::string_view type) const -> http::Result<dj::Json> {
		return m_gateway.get_json(build_request(query, type), create_secret())
			.and_then([](http::Response<dj::Json> response) {
				return validate_response(std::move(response));
			});
	}

	std::optional<kcurl::Curl> m_curl{};
	HttpGateway m_gateway{};
	std::string m_api_token{};
};
} // namespace

void Movie::serialize_to(std::string& out) const {
	std::format_to(
		std::back_inserter(out), "movie:\n title: {}\n year: {}\n imdb_id: {}\n plot: {}", title, year, imdb_id, plot);
}

void Episode::serialize_to(std::string& out) const {
	std::format_to(std::back_inserter(out),
				   "episode:\n title: {}\n number: {}\n imdb_id: {}\n plot: {}",
				   title,
				   number,
				   imdb_id,
				   plot);
}

void Season::serialize_to(std::string& out) const {
	std::format_to(std::back_inserter(out), " title: {}\n number: {}\n episodes:\n", title, number);
	for (auto const& episode : episodes) {
		std::format_to(std::back_inserter(out), "  S{:02}{:02} - {}\n", number, episode.number, episode.title);
	}
}

void Series::serialize_to(std::string& out) const {
	std::format_to(std::back_inserter(out),
				   " title: {}\n year: {}\n imdb_id: {}\n total seasons: {}\n plot: {}\n",
				   title,
				   year,
				   imdb_id,
				   total_seasons,
				   plot);
}

auto IService::create(std::string api_token, Curl const curl) -> std::unique_ptr<IService> {
	return std::make_unique<Service>(std::move(api_token), curl);
}
} // namespace vifo::omdb

namespace vifo {
namespace {
namespace json_key {
constexpr std::string_view title_v{"Title"};
constexpr std::string_view year_v{"Year"};
constexpr std::string_view imdb_id_v{"imdbID"};
constexpr std::string_view plot_v{"Plot"};
constexpr std::string_view episode_v{"Episode"};
constexpr std::string_view season_v{"Season"};
constexpr std::string_view episodes_v{"Episodes"};
constexpr std::string_view total_seasons_v{"totalSeasons"};
} // namespace json_key

void from_string(dj::Json const& in, int& out) {
	auto text = in.as_string_view();
	auto end_index = text.size();
	if (auto const i = text.find('-'); i > 0 && i < std::string_view::npos) {
		end_index = i;
	}
	out = klib::string_to_number(text.substr(0, end_index), out);
}
} // namespace
} // namespace vifo

void vifo::from_json(dj::Json const& json, omdb::Movie& out) {
	from_json(json[json_key::title_v], out.title);
	from_json(json[json_key::imdb_id_v], out.imdb_id);
	from_string(json[json_key::year_v], out.year);
	from_json(json[json_key::plot_v], out.plot);
}

void vifo::from_json(dj::Json const& json, omdb::Episode& out) {
	from_string(json[json_key::episode_v], out.number);
	from_json(json[json_key::title_v], out.title);
	from_json(json[json_key::imdb_id_v], out.imdb_id);
	from_json(json[json_key::plot_v], out.plot);
}

void vifo::from_json(dj::Json const& json, omdb::Season& out) {
	from_string(json[json_key::season_v], out.number);
	from_json(json[json_key::title_v], out.title);
	for (auto const& in : json[json_key::episodes_v].as_array()) {
		from_json(in, out.episodes.emplace_back());
	}
}

void vifo::from_json(dj::Json const& json, omdb::Series& out) {
	from_json(json[json_key::title_v], out.title);
	from_string(json[json_key::year_v], out.year);
	from_json(json[json_key::imdb_id_v], out.imdb_id);
	from_json(json[json_key::plot_v], out.plot);
	from_string(json[json_key::total_seasons_v], out.total_seasons);
}
