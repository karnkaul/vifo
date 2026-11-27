export module vifo.expression;

export import vifo.types;

export namespace vifo {
enum class Identifier : std::int8_t {
	Title,
	Year,
	SeasonIndex,
	EpisodeTitle,
	EpisodeIndex,
};
auto const identifier_name_map = klib::EnumNameMap<Identifier>{
	{Identifier::Title, "title"},
	{Identifier::Year, "year"},
	{Identifier::EpisodeTitle, "episode_title"},
	{Identifier::SeasonIndex, "season_index"},
	{Identifier::EpisodeIndex, "episode_index"},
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
} // namespace vifo
