export module vifo.expression;

export import vifo.types;

export namespace vifo {
enum class Identifier : std::int8_t {
	Title,
	Year,
	SeasonIndex,
	EpisodeTitle,
	EpisodeIndex,
	ImdbId,
};
auto const identifier_name_map = klib::EnumNameMap<Identifier>{
	{Identifier::Title, "title"},
	{Identifier::Year, "year"},
	{Identifier::EpisodeTitle, "episode_title"},
	{Identifier::SeasonIndex, "season_index"},
	{Identifier::EpisodeIndex, "episode_index"},
	{Identifier::ImdbId, "imdb_id"},
};

class Expression {
  public:
	using Atom = std::variant<Identifier, std::string>;

	[[nodiscard]] static auto create(std::string_view text) -> Result<Expression>;

	[[nodiscard]] auto get_atoms() const -> std::span<Atom const> { return m_atoms; }

  private:
	std::vector<Atom> m_atoms{};
};

class MovieExpression {
  public:
	[[nodiscard]] static auto create(MovieTemplate const& movie_template) -> Result<MovieExpression>;

	[[nodiscard]] auto get_video() const -> Expression const& { return m_video; }
	[[nodiscard]] auto get_directory() const -> Expression const& { return m_directory; }

  private:
	Expression m_video;
	Expression m_directory;
};

class SeriesExpression {
  public:
	[[nodiscard]] static auto create(SeriesTemplate const& series_template) -> Result<SeriesExpression>;

	[[nodiscard]] auto get_titled_video() const -> Expression const& { return m_titled_video; }
	[[nodiscard]] auto get_untitled_video() const -> Expression const& { return m_untitled_video; }
	[[nodiscard]] auto get_season_directory() const -> Expression const& { return m_season_directory; }
	[[nodiscard]] auto get_series_directory() const -> Expression const& { return m_series_directory; }

  private:
	Expression m_titled_video;
	Expression m_untitled_video;
	Expression m_season_directory;
	Expression m_series_directory;
};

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

	[[nodiscard]] auto interpolate_movie_video(Environment const& environment) const -> std::string;
	[[nodiscard]] auto interpolate_movie_directory(Environment const& environment) const -> std::string;

	[[nodiscard]] auto interpolate_titled_episode(Environment const& environment) const -> std::string;
	[[nodiscard]] auto interpolate_untitled_episode(Environment const& environment) const -> std::string;
	[[nodiscard]] auto interpolate_series_directory(Environment const& environment) const -> std::string;
	[[nodiscard]] auto interpolate_season_directory(Environment const& environment) const -> std::string;

  private:
	MovieExpression m_movie;
	SeriesExpression m_series;
};
} // namespace vifo
