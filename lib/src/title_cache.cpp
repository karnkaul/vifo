module vifo.title_cache;

import vifo.util;

namespace vifo {
namespace {
[[nodiscard]] constexpr auto to_year_if(int const year) -> std::optional<int> {
	if (year <= 0) {
		return {};
	}
	return year;
}
} // namespace

auto MovieCache::CachedMovie::is_match(TitleInfo const& inferred) const -> bool {
	if (!util::iequals(inferred.title, inferred_title)) {
		return false;
	}
	if (inferred_year > 0 && inferred.year > 0 && inferred.year != inferred_year) {
		return false;
	}
	return true;
}

MovieCache::MovieCache(omdb::IService const& omdb) : m_omdb(&omdb) {}

auto MovieCache::get_omdb_title(TitleInfo const& inferred) -> std::optional<TitleInfo> {
	if (inferred.title.empty() || inferred.is_episode()) {
		return {};
	}

	auto const it = std::ranges::find_if(m_movies, [&](CachedMovie const& cm) {
		return cm.is_match(inferred);
	});
	if (it != m_movies.end()) {
		return it->omdb_title;
	}

	auto& movie = m_movies.emplace_back(CachedMovie{
		.inferred_title = inferred.title,
		.inferred_year = inferred.year,
	});

	auto const result = m_omdb->search_movie(inferred.title, to_year_if(inferred.year));
	if (!result) {
		m_log.warn("Failed to fetch movie: '{}'", inferred.title);
		return {};
	}

	movie.omdb_title = TitleInfo{
		.title = result->payload.title,
		.year = result->payload.year,
	};
	return movie.omdb_title;
}

auto EpisodeCache::CachedSeries::is_match(TitleInfo const& inferred) const -> bool {
	return util::iequals(inferred.title, inferred_title) && inferred.year == inferred_year;
}

EpisodeCache::EpisodeCache(omdb::IService const& omdb) : m_omdb(&omdb) {}

auto EpisodeCache::get_omdb_title(TitleInfo const& inferred) -> std::optional<TitleInfo> {
	if (inferred.title.empty()) {
		return {};
	}

	auto& series = get_series(inferred);
	if (!inferred.is_episode()) {
		return series.omdb_title;
	}

	auto& season = get_season(series, inferred.episode_index->season);

	auto const pred = [number = inferred.episode_index->episode](TitleInfo const& ti) {
		return ti.episode_index->episode == number;
	};
	auto const it = std::ranges::find_if(season.episodes, pred);
	if (it != season.episodes.end()) {
		return *it;
	}

	m_log.warn("Nonexistent episode {} for series: '{}'", *inferred.episode_index, inferred.title);
	return {};
}

auto EpisodeCache::get_series(TitleInfo const& inferred) -> CachedSeries& {
	auto const it = std::ranges::find_if(m_series, [&](CachedSeries const& cs) {
		return cs.is_match(inferred);
	});
	if (it != m_series.end()) {
		return *it;
	}

	auto& series = m_series.emplace_back(CachedSeries{
		.inferred_title = inferred.title,
		.inferred_year = inferred.year,
	});

	auto result = m_omdb->search_series(inferred.title, to_year_if(inferred.year));
	if (!result) {
		m_log.warn("Failed to find series: '{}'", inferred.title);
		return series;
	}

	series.omdb_title = TitleInfo{
		.title = std::move(result->payload.title),
		.year = result->payload.year,
	};

	return series;
}

auto EpisodeCache::get_season(CachedSeries& series, int const season_number) -> CachedSeason& {
	auto const it = std::ranges::find_if(series.seasons, [season_number](CachedSeason const& cs) {
		return cs.season_number == season_number;
	});
	if (it != series.seasons.end()) {
		return *it;
	}

	auto& season = series.seasons.emplace_back(CachedSeason{
		.season_number = season_number,
	});

	auto const search_title = [&] -> std::string_view {
		if (series.omdb_title) {
			return series.omdb_title->title;
		}
		return series.inferred_title;
	}();

	auto const year = [&] -> std::optional<int> {
		if (series.omdb_title && series.omdb_title->year > 0) {
			return series.omdb_title->year;
		}
		return to_year_if(series.inferred_year);
	}();

	auto result = m_omdb->search_season(search_title, season_number, year);
	if (!result) {
		m_log.warn("Failed to fetch S{:02} for series: '{}'", season_number, series.inferred_title);
		return season;
	}

	for (auto& omdb_episode : result->payload.episodes) {
		auto episode = TitleInfo{
			.title = result->payload.title,
			.episode_title = std::move(omdb_episode.title),
			.episode_index = EpisodeIndex{.season = season_number, .episode = omdb_episode.number},
			.year = series.omdb_title->year,
		};
		season.episodes.push_back(std::move(episode));
	}

	return season;
}

TitleCache::TitleCache(std::string api_token, omdb::Curl const curl)
	: m_omdb(omdb::IService::create(std::move(api_token), curl)),
	  m_movie_cache(*m_omdb),
	  m_episode_cache(*m_omdb) {}

auto TitleCache::get_omdb_title(TitleInfo const& inferred) -> std::optional<TitleInfo> {
	if (inferred.is_episode()) {
		return m_episode_cache.get_omdb_title(inferred);
	}
	return m_movie_cache.get_omdb_title(inferred);
}
} // namespace vifo
