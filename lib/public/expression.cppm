export module vifo.expression;

export import vifo.types;

export namespace vifo {
enum class Identifier : std::int8_t {
	Title,
	Year,
	SeasonIndex,
	EpisodeTitle,
	EpisodeIndex,
	SubtitleNumber,
};
auto const identifier_name_map = klib::EnumNameMap<Identifier>{
	{Identifier::Title, "title"},
	{Identifier::Year, "year"},
	{Identifier::EpisodeTitle, "episode_title"},
	{Identifier::SeasonIndex, "season_index"},
	{Identifier::EpisodeIndex, "episode_index"},
	{Identifier::SubtitleNumber, "subtitle_number"},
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

class SubtitleExpression {
  public:
	[[nodiscard]] static auto create(SubtitleTemplate const& subtitle_template) -> Result<SubtitleExpression>;

	[[nodiscard]] auto get_file() const -> Expression const& { return m_file; }

  private:
	Expression m_file;
};

class Expressions {
  public:
	[[nodiscard]] static auto create(Templates const& templates) -> Result<Expressions>;

	[[nodiscard]] auto get_movie() const -> MovieExpression const& { return m_movie; }
	[[nodiscard]] auto get_series() const -> SeriesExpression const& { return m_series; }
	[[nodiscard]] auto get_subtitle() const -> SubtitleExpression const& { return m_subtitle; }

  private:
	MovieExpression m_movie;
	SeriesExpression m_series;
	SubtitleExpression m_subtitle;
};
} // namespace vifo
