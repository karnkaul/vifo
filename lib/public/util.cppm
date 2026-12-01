export module vifo.util;

export import vifo.types;

export namespace vifo::util {
[[nodiscard]] constexpr auto to_lower(char c) {
	if (c >= 'A' && c <= 'Z') {
		c += static_cast<char>('a' - 'A');
	}
	return c;
}
void to_lower(std::string& out);

void join_to(std::string& out, std::string_view item, std::string_view delimiter = " ");
[[nodiscard]] auto iequals(std::string_view a, std::string_view b) -> bool;

[[nodiscard]] constexpr auto starts_with_bracket(std::string_view const text) {
	return !text.empty() && (text.front() == '[' || text.front() == '(');
}
[[nodiscard]] constexpr auto ends_with_bracket(std::string_view const text) {
	return !text.empty() && (text.back() == ']' || text.back() == ')');
}

[[nodiscard]] constexpr auto trim_brackets(std::string_view in) {
	while (starts_with_bracket(in)) {
		in.remove_prefix(1);
	}
	while (ends_with_bracket(in)) {
		in.remove_suffix(1);
	}
	return in;
}

[[nodiscard]] auto cleanup_title_text(std::string_view text) -> std::string;

constexpr auto video_extensions_v = std::array{".mp4", ".mkv", ".avi", ".m4v", ".webm"};
constexpr auto is_video_file(std::string_view const extension) {
	return std::ranges::find(video_extensions_v, extension) != video_extensions_v.end();
}

constexpr auto subtitle_extensions_v = std::array{".srt"};
constexpr auto is_subtitle_file(std::string_view const extension) {
	return std::ranges::find(subtitle_extensions_v, extension) != subtitle_extensions_v.end();
}

[[nodiscard]] auto parse_title_info(fs::path const& path) -> TitleInfo;
[[nodiscard]] auto to_table(TitleInfo const& title_info) -> std::string;

[[nodiscard]] auto sanitize_for_path(std::string_view text, char replace = '\0') -> std::string;

auto set_entry_flags(std::span<RenameEntry> out) -> EntryFlag;

[[nodiscard]] auto to_entry_list(std::span<RenameEntry const> entries) -> EntryList;

[[nodiscard]] auto prompt_confirmation(std::string_view message) -> bool;
} // namespace vifo::util
