module vifo.title_database;

namespace vifo {
namespace {
[[nodiscard]] auto to_key(TitleInfo const& title_info) {
	auto ret = std::string{};
	if (title_info.is_episode()) {
		ret.append("[series]");
	} else {
		ret.append("[movie]");
	}
	ret.append(title_info.title);
	if (title_info.year) {
		std::format_to(std::back_inserter(ret), " [{}]", *title_info.year);
	}

	return ret;
}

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
	if (!inferred.is_episode()) {
		return get_movie_title(inferred, imdb_id);
	}

	auto& season_map = get_season_map(inferred, imdb_id);
	return get_episode(season_map, inferred);
}

auto TitleDatabase::get_movie_title(TitleInfo const& inferred, std::string_view const imdb_id)
	-> std::optional<TitleInfo> {
	auto const key = to_key(inferred);
	if (auto const it = m_movies.find(key); it != m_movies.end()) {
		return it->second;
	}

	auto const query = imdb_id.empty() ? inferred.title : imdb_id;

	auto& ret = m_movies[key];
	auto omdb_title = m_omdb->search_movie(query, inferred.year);
	if (!omdb_title) {
		// TODO
		return {};
	}

	ret = to_title(std::move(omdb_title->payload));
	return ret;
}

auto TitleDatabase::get_season_map(TitleInfo const& inferred, std::string_view const imdb_id) -> SeasonMap& {
	auto const key = to_key(inferred);
	if (auto const it = m_series.find(key); it != m_series.end()) {
		return it->second;
	}

	auto const query = imdb_id.empty() ? inferred.title : imdb_id;

	auto& ret = m_series[key];

	auto omdb_title = m_omdb->search_series(query, inferred.year);
	if (!omdb_title) {
		// TODO
		return ret;
	}

	ret.series = to_title(std::move(omdb_title->payload));
	return ret;
}

auto TitleDatabase::get_episode(SeasonMap& season_map, TitleInfo const& inferred) const -> std::optional<TitleInfo> {
	auto const index = inferred.episode_index.value();
	if (auto const it = season_map.episodes.find(index); it != season_map.episodes.end()) {
		return it->second;
	}

	if (!season_map.series) {
		return {};
	}

	auto omdb_season = m_omdb->search_season(season_map.series->imdb_id, index.season, inferred.year);
	if (!omdb_season) {
		// TODO
		return season_map.episodes[index];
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
		season_map.episodes.insert_or_assign(episode_index, std::move(episode));
	}

	return season_map.episodes[index];
}
} // namespace vifo
