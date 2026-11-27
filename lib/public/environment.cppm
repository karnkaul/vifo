export module vifo.environment;

export import vifo.expression;
export import vifo.title;

export namespace vifo {
class Environment {
  public:
	[[nodiscard]] auto get_value(Identifier identifier) const -> std::string_view;
	void set_value(Identifier identifier, std::string value);

	void set_title(TitleInfo title_info);

	[[nodiscard]] auto interpolate(Expression const& expression) const -> std::string;

  private:
	std::flat_map<Identifier, std::string> m_values{};
};

class Interpolator {
  public:
	[[nodiscard]] static auto create(Templates const& templates) -> Result<Interpolator>;

	[[nodiscard]] auto get_movie_expression() const -> MovieExpression const& { return m_movie; }
	[[nodiscard]] auto get_series_expression() const -> SeriesExpression const& { return m_series; }
	[[nodiscard]] auto get_subtitle_expression() const -> SubtitleExpression const& { return m_subtitle; }

	[[nodiscard]] auto interpolate_movie_video(Environment const& environment) const -> std::string;
	[[nodiscard]] auto interpolate_movie_directory(Environment const& environment) const -> std::string;

	[[nodiscard]] auto interpolate_titled_episode(Environment const& environment) const -> std::string;
	[[nodiscard]] auto interpolate_untitled_episode(Environment const& environment) const -> std::string;
	[[nodiscard]] auto interpolate_series_directory(Environment const& environment) const -> std::string;
	[[nodiscard]] auto interpolate_season_directory(Environment const& environment) const -> std::string;

	[[nodiscard]] auto interpolate_subtitle(Environment const& environment) const -> std::string;

  private:
	MovieExpression m_movie;
	SeriesExpression m_series;
	SubtitleExpression m_subtitle;
};
} // namespace vifo
