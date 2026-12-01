export module vifo.title_cache;

export import vifo.omdb;
export import vifo.types;

import klib.log;

namespace vifo {
struct CachedTitle {
	[[nodiscard]] auto is_match(TitleInfo const& inferred) const -> bool;

	[[nodiscard]] auto get_search_title() const -> std::string_view;
	[[nodiscard]] auto get_search_year() const -> std::optional<int>;

	std::string inferred_title{};
	std::optional<int> inferred_year{};
	std::optional<TitleInfo> omdb_title{};
};
} // namespace vifo

export namespace vifo {
class MovieCache {
  public:
	explicit MovieCache(omdb::IService const& omdb);

	[[nodiscard]] auto get_omdb_title(TitleInfo const& inferred) -> std::optional<TitleInfo>;

  private:
	klib::log::Typed<MovieCache> m_log{};
	klib::Ptr<omdb::IService const> m_omdb{};

	std::vector<CachedTitle> m_movies{};
};

class EpisodeCache {
  public:
	explicit EpisodeCache(omdb::IService const& omdb);

	[[nodiscard]] auto get_omdb_title(TitleInfo const& inferred) -> std::optional<TitleInfo>;

  private:
	struct CachedSeason {
		SeasonIndex index{};
		std::vector<TitleInfo> episodes{};
	};

	struct CachedSeries {
		CachedTitle cached_title{};
		std::vector<CachedSeason> seasons{};
	};

	[[nodiscard]] auto get_series(TitleInfo const& inferred) -> CachedSeries&;
	[[nodiscard]] auto get_season(CachedSeries& series, SeasonIndex index) -> CachedSeason&;

	klib::log::Typed<EpisodeCache> m_log{};
	klib::Ptr<omdb::IService const> m_omdb{};

	std::vector<CachedSeries> m_series{};
};

class TitleCache {
  public:
	explicit TitleCache(std::string api_token, omdb::Curl curl = omdb::Curl::Internal);

	[[nodiscard]] auto get_omdb_title(TitleInfo const& inferred) -> std::optional<TitleInfo>;

  private:
	std::unique_ptr<omdb::IService> m_omdb;
	MovieCache m_movie_cache;
	EpisodeCache m_episode_cache;
};
} // namespace vifo
