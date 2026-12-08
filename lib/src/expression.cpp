module vifo.expression;

namespace vifo {
auto Expression::create(std::string_view const text) -> Result<Expression> {
	if (text.empty()) {
		return to_error(Error::Type::Syntax, "Expression text is empty");
	}

	auto ret = Expression{};
	auto error_message = std::string{};
	auto const per_token = [&](klib::lerp_expr::Token const& token) {
		if (!error_message.empty()) {
			return;
		}

		switch (token.type) {
		case klib::lerp_expr::Token::Type::String: ret.m_atoms.emplace_back(std::string{token.lexeme}); break;
		case klib::lerp_expr::Token::Type::Identifier: {
			auto const identifier = identifier_name_map.to_enum(token.lexeme);
			if (!identifier) {
				error_message = std::format("Unrecognized identifier: '{}'", token.lexeme);
				klib::lerp_expr::Token::Highlight{}.format_to(error_message, token, text);
				return;
			}

			ret.m_atoms.emplace_back(*identifier);
			break;
		}
		}
	};

	klib::lerp_expr::tokenize(text, per_token);
	if (!error_message.empty()) {
		return to_error(Error::Type::Syntax, error_message);
	}

	return ret;
}

auto MovieExpression::create(MovieTemplate const& movie_template) -> Result<MovieExpression> {
	auto ret = MovieExpression{};
	return Expression::create(movie_template.video)
		.and_then([&](Expression expression) {
			ret.m_video = std::move(expression);
			return Expression::create(movie_template.directory);
		})
		.transform([&](Expression expression) {
			ret.m_directory = std::move(expression);
			return std::move(ret);
		});
}

auto SeriesExpression::create(SeriesTemplate const& series_template) -> Result<SeriesExpression> {
	auto ret = SeriesExpression{};
	return Expression::create(series_template.titled_video)
		.and_then([&](Expression expression) {
			ret.m_titled_video = std::move(expression);
			return Expression::create(series_template.untitled_video);
		})
		.and_then([&](Expression expression) {
			ret.m_untitled_video = std::move(expression);
			return Expression::create(series_template.season_directory);
		})
		.and_then([&](Expression expression) {
			ret.m_season_directory = std::move(expression);
			return Expression::create(series_template.series_directory);
		})
		.transform([&](Expression expression) {
			ret.m_series_directory = std::move(expression);
			return std::move(ret);
		});
}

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

	auto year = title_info.year ? std::format("{}", *title_info.year) : std::string{};
	set_value(Identifier::Year, std::move(year));

	set_value(Identifier::EpisodeTitle, std::move(title_info.episode_title));

	auto season_index =
		title_info.episode_index ? std::format("{}", title_info.episode_index->to_season_index()) : std::string{};
	set_value(Identifier::SeasonIndex, std::move(season_index));

	auto episode_index = title_info.episode_index ? std::format("{}", *title_info.episode_index) : std::string{};
	set_value(Identifier::EpisodeIndex, std::move(episode_index));

	set_value(Identifier::ImdbId, std::move(title_info.imdb_id));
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
		.transform([&](SeriesExpression series) {
			ret.m_series = std::move(series);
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
} // namespace vifo
