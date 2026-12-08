module vifo.util;

import klib.cli;

namespace vifo {
namespace util {
namespace {
struct SplitPaths {
	fs::path common_ancestor;
	fs::path src_suffix;
	fs::path dst_suffix;
};

[[nodiscard]] auto split_common_ancestor(fs::path const& src, fs::path const& dst) -> SplitPaths {
	// Normalize lexical dot/dot-dot components first so "./a/b" matches "a/b"
	auto const norm_src = src.lexically_normal();
	auto const norm_dst = dst.lexically_normal();

	auto const [it_src, it_dst] = std::ranges::mismatch(norm_src, norm_dst);

	auto common = fs::path{};
	for (auto it = norm_src.begin(); it != it_src; ++it) {
		common /= *it;
	}

	auto src_rem = fs::path{};
	for (auto it = it_src; it != norm_src.end(); ++it) {
		src_rem /= *it;
	}

	auto dst_rem = fs::path{};
	for (auto it = it_dst; it != norm_dst.end(); ++it) {
		dst_rem /= *it;
	}

	return SplitPaths{
		.common_ancestor = std::move(common),
		.src_suffix = std::move(src_rem),
		.dst_suffix = std::move(dst_rem),
	};
}
} // namespace
} // namespace util

void util::to_lower(std::string& out) {
	for (char& c : out) {
		c = to_lower(c);
	}
}

void util::join_to(std::string& out, std::string_view const item, std::string_view const delimiter) {
	if (item.empty()) {
		return;
	}

	if (!out.empty()) {
		out.append(delimiter);
	}

	out.append(item);
}

auto util::iequals(std::string_view const a, std::string_view const b) -> bool {
	if (a.size() != b.size()) {
		return false;
	}

	auto const pred = [](auto const& sb) {
		auto const [lhs, rhs] = sb;
		return to_lower(lhs) == to_lower(rhs);
	};
	return std::ranges::all_of(std::views::zip(a, b), pred);
}

auto util::cleanup_title_text(std::string_view const text) -> std::string {
	auto ret = std::string{text};
	std::ranges::replace(ret, '.', ' ');
	std::ranges::replace(ret, '_', ' ');
	std::ranges::replace(ret, '`', '\'');
	return ret;
}

auto util::sanitize_for_path(std::string_view const text, char const replace) -> std::string {
	static constexpr auto forbidden_v = std::array{'<', '>', ':', '\"', '|', '?', '*'};
	auto ret = std::string{};
	ret.reserve(text.size());
	for (char c : text) {
		if (std::ranges::find(forbidden_v, c) != forbidden_v.end()) {
			if (replace == '\0') {
				continue;
			}
			c = replace;
		} else if (c == '`') {
			c = '\'';
		}

		ret.push_back(c);
	}
	return ret;
}

auto util::set_entry_flags(std::span<RenameEntry> out) -> EntryFlag {
	auto ret = EntryFlag::None;

	auto counts = std::unordered_map<fs::path, int>{};
	for (auto& entry : out) {
		entry.flags = EntryFlag::None;
		auto& count = counts[entry.destination];
		++count;
		if (count > 1) {
			ret |= EntryFlag::Duplicate;
		}
	}

	auto err = std::error_code{};
	for (auto& entry : out) {
		if (fs::exists(entry.destination, err)) {
			entry.flags |= EntryFlag::Exists;
			ret |= EntryFlag::Exists;
		}
		if (counts[entry.destination] > 1) {
			entry.flags |= EntryFlag::Duplicate;
		}
	}

	return ret;
}

auto util::to_entry_list(std::span<RenameEntry const> entries) -> EntryList {
	auto map = std::flat_map<fs::path, std::vector<RenameEntry>>{};
	for (auto const& in : entries) {
		auto split_paths = split_common_ancestor(in.source, in.destination);
		auto out = RenameEntry{
			.source = std::move(split_paths.src_suffix),
			.destination = std::move(split_paths.dst_suffix),
			.flags = in.flags,
		};
		map[split_paths.common_ancestor].push_back(std::move(out));
	}

	auto ret = EntryList{};
	for (auto [prefix, entries] : map) {
		auto directory = EntryList::Directory{.prefix = prefix, .entries = std::move(entries)};
		ret.directories.push_back(std::move(directory));
	}

	return ret;
}

auto util::prompt_confirmation(std::string_view const message) -> bool {
	auto const selection = klib::prompt::confirm(message);
	return selection == klib::prompt::Selection::Confirm;
}
} // namespace vifo

#pragma region TitleParser

namespace vifo {
namespace {
[[nodiscard]] auto to_episode_index(std::string_view const text) -> EpisodeIndex {
	static constexpr std::string_view form_v{"S00E00"};
	klib_assert(text.size() == form_v.size());
	return EpisodeIndex{
		.season = klib::string_to_number(text.substr(1, 2), 0),
		.episode = klib::string_to_number(text.substr(4, 2), 0),
	};
}

struct Word {
	std::string_view lexeme{};
	std::optional<char> separator{};
};

constexpr std::string_view word_separators_v{" .-_"};

[[nodiscard]] constexpr auto trim_title(std::string_view title) -> std::string_view {
	while (!title.empty() && word_separators_v.contains(title.front())) {
		title.remove_prefix(1);
	}
	while (!title.empty() && word_separators_v.contains(title.back())) {
		title.remove_suffix(1);
	}
	return title;
}

class WordScanner {
  public:
	explicit constexpr WordScanner(std::string_view const text) : m_remain(text) {}

	[[nodiscard]] constexpr auto scan_next(Word& out) -> bool {
		if (m_remain.empty()) {
			out = {};
			return false;
		}

		auto const i = m_remain.find_first_of(word_separators_v);
		if (i == std::string_view::npos) {
			out = Word{.lexeme = m_remain};
			m_remain = {};
			return true;
		}

		out = Word{.lexeme = m_remain.substr(0, i), .separator = m_remain.at(i)};
		m_remain.remove_prefix(i + 1);
		return true;
	}

  private:
	std::string_view m_remain;
};

[[nodiscard]] constexpr auto starts_with_bracket(std::string_view const text) {
	return text.starts_with('(') || text.starts_with('[');
}

auto match_to(std::cmatch& out, std::regex const& regex, std::string_view const text) -> bool {
	return std::regex_match(text.data(), text.data() + text.size(), out, regex);
}

auto search_to(std::cmatch& out, std::regex const& regex, std::string_view const text) -> bool {
	return std::regex_search(text.data(), text.data() + text.size(), out, regex);
}

class WordMatcher {
  public:
	[[nodiscard]] static auto self() -> WordMatcher const& {
		static auto const s_ret = WordMatcher{};
		return s_ret;
	}

	explicit WordMatcher() noexcept(false)
		: m_year(R"([1-9]\d{3})"),
		  m_episode_index(R"([Ss]\d{2}[Ee]\d{2})"),
		  m_resolution(R"([1-9]\d{2}(\d)?[a-z]+)") {}

	[[nodiscard]] auto is_metadata(std::string_view const word) const -> bool {
		auto match = std::cmatch{};
		return match_resolution(match, word) || match_year(match, word);
	}

	[[nodiscard]] auto search_episode_index(std::cmatch& out, std::string_view const text) const -> bool {
		return search_to(out, m_episode_index, text);
	}

	[[nodiscard]] auto match_year(std::cmatch& out, std::string_view const text) const -> bool {
		return match_to(out, m_year, text);
	}

	[[nodiscard]] auto match_resolution(std::cmatch& out, std::string_view const text) const -> bool {
		return match_to(out, m_resolution, text);
	}

  private:
	std::regex m_year;
	std::regex m_episode_index;
	std::regex m_resolution;
};

[[nodiscard]] auto scan_title(std::string_view const text) {
	auto ret = std::string{};
	auto scaner = WordScanner{text};
	auto word = Word{};
	while (scaner.scan_next(word)) {
		auto const is_metadata = starts_with_bracket(word.lexeme) || WordMatcher::self().is_metadata(word.lexeme);
		if (is_metadata) {
			if (!ret.empty()) {
				break;
			}

			continue;
		}

		ret.append(word.lexeme);
		if (word.separator) {
			ret.push_back(*word.separator);
		}
	}
	return std::string{trim_title(ret)};
}

struct EpisodeMatch {
	[[nodiscard]] static auto create(std::string_view const text) -> std::optional<EpisodeMatch> {
		auto match = std::cmatch{};
		if (!WordMatcher::self().search_episode_index(match, text)) {
			return {};
		}

		return EpisodeMatch{
			// NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
			.index = to_episode_index({match[0].first, match[0].second}),
			.prefix = {match.prefix().first, match.prefix().second},
			.suffix = {match.suffix().first, match.suffix().second},
		};
	}

	EpisodeIndex index{};
	std::string_view prefix{};
	std::string_view suffix{};
};

class TitleParser {
  public:
	[[nodiscard]] auto operator()(fs::path const& path) -> TitleInfo {
		m_parent = path.parent_path();

		auto const stem = path.stem().string();
		if (!parse_episode(stem)) {
			m_ret.title = scan_title(stem);
		}
		return std::move(m_ret);
	}

  private:
	auto parse_episode(std::string_view const stem) -> bool {
		auto match = EpisodeMatch::create(stem);
		if (!match) {
			return false;
		}

		// NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
		m_ret.episode_index = match->index;
		if (!match->prefix.empty()) {
			m_ret.title = scan_title(match->prefix);
		}

		if (m_ret.title.empty() && m_parent.has_parent_path()) {
			m_ret.title = scan_title(m_parent.parent_path().stem().string());
		}

		if (!match->suffix.empty()) {
			m_ret.episode_title = scan_title(match->suffix);
		}

		return true;
	}

	TitleInfo m_ret{};

	fs::path m_parent{};
};
} // namespace

auto util::parse_title_info(fs::path const& path) -> TitleInfo { return TitleParser{}(fs::weakly_canonical(path)); }

auto util::to_table(TitleInfo const& title_info) -> std::string {
	auto table = klib::TextTable::Builder{}.add_column("key").add_column("value").build();

	auto row = std::vector<std::string>{};
	row = {"title", title_info.title};
	table.push_row(std::move(row));
	row = {"imdb id", title_info.imdb_id};
	table.push_row(std::move(row));
	row = {"episode title", title_info.episode_title};
	table.push_row(std::move(row));
	row = {"episode index", title_info.episode_index ? std::format("{}", *title_info.episode_index) : std::string{}};
	table.push_row(std::move(row));
	row = {"year", title_info.year ? std::format("{}", *title_info.year) : std::string{}};
	table.push_row(std::move(row));

	return table.serialize();
}
} // namespace vifo

#pragma endregion
