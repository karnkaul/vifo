module vifo.environment;

namespace vifo {
auto Environment::get_value(Identifier const identifier) const -> std::string_view {
	auto const it = m_values.find(identifier);
	if (it == m_values.end()) {
		return {};
	}
	return it->second;
}

void Environment::set_value(Identifier const identifier, std::string value) {
	m_values.insert_or_assign(identifier, std::move(value));
}

void Environment::set_title(TitleInfo title_info) {
	set_value(Identifier::Title, std::move(title_info.title));
	set_value(Identifier::Year, std::format("{}", title_info.year));
	set_value(Identifier::EpisodeTitle, std::move(title_info.title_1));
	if (title_info.episode_index) {
		set_value(Identifier::SeasonIndex, std::format("{}", SeasonIndex{.season = title_info.episode_index->season}));
		set_value(Identifier::EpisodeIndex, std::format("{}", *title_info.episode_index));
	}

	set_value(Identifier::SubtitleNumber, "1");
}

auto Environment::interpolate(Expression const& expression) const -> std::string {
	auto ret = std::string{};
	auto const visitor = klib::Visitor{
		[&](Identifier const identifier) {
			ret.append(get_value(identifier));
		},
		[&](std::string_view const text) {
			ret.append(text);
		},
	};
	for (auto const& atom : expression.get_atoms()) {
		std::visit(visitor, atom);
	}
	return ret;
}

auto Interpolator::create(Templates const& templates) -> Result<Interpolator> {
	auto ret = Interpolator{};
	return MovieExpression::create(templates.movie)
		.and_then([&](MovieExpression movie) {
			ret.m_movie = std::move(movie);
			return SeriesExpression::create(templates.series);
		})
		.and_then([&](SeriesExpression series) {
			ret.m_series = std::move(series);
			return SubtitleExpression::create(templates.subtitle);
		})
		.transform([&](SubtitleExpression subtitle) {
			ret.m_subtitle = std::move(subtitle);
			return std::move(ret);
		});
}

auto Interpolator::interpolate_movie_video(Environment const& environment) const -> std::string {
	return environment.interpolate(get_movie_expression().get_video());
}

auto Interpolator::interpolate_movie_directory(Environment const& environment) const -> std::string {
	return environment.interpolate(get_movie_expression().get_directory());
}

auto Interpolator::interpolate_titled_episode(Environment const& environment) const -> std::string {
	return environment.interpolate(get_series_expression().get_titled_video());
}

auto Interpolator::interpolate_untitled_episode(Environment const& environment) const -> std::string {
	return environment.interpolate(get_series_expression().get_untitled_video());
}

auto Interpolator::interpolate_series_directory(Environment const& environment) const -> std::string {
	return environment.interpolate(get_series_expression().get_series_directory());
}

auto Interpolator::interpolate_season_directory(Environment const& environment) const -> std::string {
	return environment.interpolate(get_series_expression().get_season_directory());
}

auto Interpolator::interpolate_subtitle(Environment const& environment) const -> std::string {
	return environment.interpolate(get_subtitle_expression().get_file());
}
} // namespace vifo
