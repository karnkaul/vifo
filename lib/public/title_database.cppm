export module vifo.title_database;

export import vifo.omdb;
export import vifo.types;

import klib.log;

export namespace vifo {
class TitleDatabase {
  public:
	explicit TitleDatabase(omdb::IService const& omdb_service);

	[[nodiscard]] auto get_omdb_title(TitleInfo const& inferred, std::string_view imdb_id = {})
		-> std::optional<TitleInfo>;

  private:
	struct Movie {
		std::optional<TitleInfo> title{};
	};

	struct Season {
		std::flat_map<EpisodeIndex, std::optional<TitleInfo>> episodes{};
	};

	struct SeasonMap {
		std::optional<TitleInfo> series{};
		std::flat_map<SeasonIndex, Season> seasons{};
	};

	[[nodiscard]] auto get_movie_title(TitleInfo const& inferred, std::string_view imdb_id) -> std::optional<TitleInfo>;

	[[nodiscard]] auto get_season_map(TitleInfo const& inferred, std::string_view imdb_id) -> SeasonMap&;
	[[nodiscard]] auto get_season(SeasonMap& season_map, SeasonIndex index) const -> Season&;

	[[nodiscard]] auto get_episode(SeasonMap& season_map, TitleInfo const& inferred) const -> std::optional<TitleInfo>;

	klib::Ptr<omdb::IService const> m_omdb{};

	std::unordered_map<std::string, TitleInfo> m_movies{};
	std::unordered_map<std::string, SeasonMap> m_series{};
};
} // namespace vifo
