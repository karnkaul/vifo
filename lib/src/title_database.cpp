module vifo.title_database;

namespace vifo {
namespace {
template <typename T>
	requires(std::same_as<T, omdb::Movie> || std::same_as<T, omdb::Series>)
[[nodiscard]] auto to_title(T t) {
	auto ret = TitleInfo{
		.title = std::move(t.title),
		.imdb_id = std::move(t.imdb_id),
	};
	if (t.year > 0) {
		ret.year = t.year;
	}
	return ret;
}
} // namespace

TitleDatabase::TitleDatabase(omdb::IService const& omdb_service) : m_omdb(&omdb_service) {}

auto TitleDatabase::get_omdb_title(TitleInfo const& inferred, std::string_view const imdb_id)
	-> std::optional<TitleInfo> {
	if (inferred.title.empty()) {
		return {};
	}

	if (!inferred.is_episode()) {
		return get_movie_title(inferred, imdb_id);
	}

	auto& season_map = get_season_map(inferred, imdb_id);
	return get_episode(season_map, inferred);
}

auto TitleDatabase::get_movie_title(TitleInfo const& inferred, std::string_view const imdb_id)
	-> std::optional<TitleInfo> {
	if (auto const it = m_movies.find(inferred.title); it != m_movies.end()) {
		return it->second;
	}

	auto const query = imdb_id.empty() ? inferred.title : imdb_id;

	auto& ret = m_movies[inferred.title];
	auto omdb_title = m_omdb->search_movie(query, inferred.year);
	if (!omdb_title) {
		// TODO
		return {};
	}

	ret = to_title(std::move(omdb_title->payload));
	return ret;
}

auto TitleDatabase::get_season_map(TitleInfo const& inferred, std::string_view const imdb_id) -> SeasonMap& {
	if (auto const it = m_series.find(inferred.title); it != m_series.end()) {
		return it->second;
	}

	auto const query = imdb_id.empty() ? inferred.title : imdb_id;

	auto& ret = m_series[inferred.title];

	auto omdb_title = m_omdb->search_series(query, inferred.year);
	if (!omdb_title) {
		// TODO
		return ret;
	}

	ret.series = to_title(std::move(omdb_title->payload));
	return ret;
}

auto TitleDatabase::get_season(SeasonMap& season_map, SeasonIndex index) const -> Season& {
	if (auto const it = season_map.seasons.find(index); it != season_map.seasons.end()) {
		return it->second;
	}

	auto& ret = season_map.seasons[index];
	if (!season_map.series) {
		return ret;
	}

	auto omdb_season = m_omdb->search_season(season_map.series->imdb_id, index.season);

	if (!omdb_season) {
		// TODO
		return ret;
	}

	for (auto& in : omdb_season->payload.episodes) {
		auto const episode_index = EpisodeIndex{.season = index.season, .episode = in.number};
		auto episode = TitleInfo{
			.title = season_map.series->title,
			.imdb_id = season_map.series->imdb_id,
			.episode_title = std::move(in.title),
			.episode_index = episode_index,
			.year = season_map.series->year,
		};
		ret.episodes.insert_or_assign(episode_index, std::move(episode));
	}

	return ret;
}

auto TitleDatabase::get_episode(SeasonMap& season_map, TitleInfo const& inferred) const -> std::optional<TitleInfo> {
	if (!inferred.is_episode()) {
		return {};
	}

	auto& season = get_season(season_map, inferred.episode_index->to_season_index());
	auto const it = season.episodes.find(*inferred.episode_index);
	if (it == season.episodes.end()) {
		return {};
	}

	return it->second;
}
} // namespace vifo
