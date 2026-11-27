export module vifo.util;

export import vifo.types;

export namespace vifo::util {
class RegexMatcher {
  public:
	[[nodiscard]] static auto create(std::string_view pattern) -> Result<RegexMatcher>;

	auto set_pattern(std::string_view pattern) -> Result<void>;

	auto get_matches_to(std::vector<std::string>& out, std::string_view text) const -> bool;
	[[nodiscard]] auto get_matches(std::string_view text) const -> std::vector<std::string>;
	[[nodiscard]] auto get_match(std::string_view text) const -> std::string;

  private:
	[[nodiscard]] auto get_cmatch(std::string_view text) const -> std::cmatch;

	std::regex m_regex{};
};

class Matcher {
  public:
	explicit Matcher() noexcept(false);

	[[nodiscard]] auto match_episode_id(std::string_view text, int& out_season, int& out_episode) const -> bool;
	[[nodiscard]] auto match_year(std::string_view text, int& out_year) const -> bool;
	[[nodiscard]] auto match_resolution(std::string_view text, std::string& out_resolution) const -> bool;

  private:
	util::RegexMatcher m_episode_id;
	util::RegexMatcher m_year;
	util::RegexMatcher m_resolution;

	mutable std::vector<std::string> m_matches{};
};

[[nodiscard]] constexpr auto to_lower(char c) {
	if (c >= 'A' && c <= 'Z') {
		c += static_cast<char>('a' - 'A');
	}
	return c;
}
void to_lower(std::string& out);

void join_to(std::string& out, std::string_view item, std::string_view delimiter = " ");
[[nodiscard]] auto iequals(std::string_view a, std::string_view b) -> bool;

constexpr auto video_extensions_v = std::array{".mp4", ".mkv", ".avi", ".m4v", ".webm"};
constexpr auto is_video_file(std::string_view const extension) {
	return std::ranges::find(video_extensions_v, extension) != video_extensions_v.end();
}

constexpr auto subtitle_extensions_v = std::array{".srt"};
constexpr auto is_subtitle_file(std::string_view const extension) {
	return std::ranges::find(subtitle_extensions_v, extension) != subtitle_extensions_v.end();
}
} // namespace vifo::util
