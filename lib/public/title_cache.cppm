export module vifo.title_cache;

export import vifo.omdb;
export import vifo.title_info;

import klib.log;

export namespace vifo {
class MovieCache {
  public:
	explicit MovieCache(omdb::IService const& omdb);

	[[nodiscard]] auto get_omdb_title(TitleInfo const& inferred) -> std::optional<TitleInfo>;

  private:
	struct CachedMovie {
		[[nodiscard]] auto is_match(TitleInfo const& inferred) const -> bool;

		std::string inferred_title{};
		std::optional<int> inferred_year{};

		std::optional<TitleInfo> omdb_title{};
	};

	klib::log::Typed<MovieCache> m_log{};
	klib::Ptr<omdb::IService const> m_omdb{};

	std::vector<CachedMovie> m_movies{};
};

class EpisodeCache {
  public:
	explicit EpisodeCache(omdb::IService const& omdb);

	[[nodiscard]] auto get_omdb_title(TitleInfo const& inferred) -> std::optional<TitleInfo>;

  private:
	struct CachedSeason {
		int season_number{};
		std::vector<TitleInfo> episodes{};
	};

	struct CachedSeries {
		[[nodiscard]] auto is_match(TitleInfo const& inferred) const -> bool;

		std::string inferred_title{};
		std::optional<int> inferred_year{};
		std::optional<TitleInfo> omdb_title{};
		std::vector<CachedSeason> seasons{};
	};

	[[nodiscard]] auto get_series(TitleInfo const& inferred) -> CachedSeries&;
	[[nodiscard]] auto get_season(CachedSeries& series, int season_number) -> CachedSeason&;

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
