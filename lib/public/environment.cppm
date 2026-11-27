export module vifo.environment;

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

class Environment {
  public:
	[[nodiscard]] auto get_value(Identifier identifier) const -> std::string_view;
	void set_value(Identifier identifier, std::string value);

	[[nodiscard]] auto interpolate(Expression const& expression) const -> std::string;

  private:
	std::flat_map<Identifier, std::string> m_values{};
};
} // namespace vifo
