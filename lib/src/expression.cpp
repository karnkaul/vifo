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

auto SubtitleExpression::create(SubtitleTemplate const& subtitle_template) -> Result<SubtitleExpression> {
	auto ret = SubtitleExpression{};
	return Expression::create(subtitle_template.file).transform([&](Expression expression) {
		ret.m_file = std::move(expression);
		return std::move(ret);
	});
}

auto Expressions::create(Templates const& templates) -> Result<Expressions> {
	auto ret = Expressions{};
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
} // namespace vifo
