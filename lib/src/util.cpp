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

auto search_to(std::cmatch& out, std::regex const& regex, std::string_view const text) -> bool {
	return std::regex_search(text.data(), text.data() + text.size(), out, regex);
}

struct TitleYear {
	std::string title{};
	std::optional<int> year{};
};

class ComponentMatcher {
  public:
	[[nodiscard]] static auto self() -> ComponentMatcher const& {
		static auto const s_ret = ComponentMatcher{};
		return s_ret;
	}

	explicit ComponentMatcher() noexcept(false)
		: m_year(R"([1-9]\d{3})"),
		  m_episode_index(R"([Ss]\d{2}[Ee]\d{2})"),
		  m_resolution(R"([1-9]\d{2}(\d)?[a-z]+)") {}

	auto search_year(std::cmatch& out, std::string_view const text) const -> bool {
		return search_to(out, m_year, text);
	}

	auto search_episode_index(std::cmatch& out, std::string_view const text) const -> bool {
		return search_to(out, m_episode_index, text);
	}

	auto search_resolution(std::cmatch& out, std::string_view const text) const -> bool {
		return search_to(out, m_resolution, text);
	}

  private:
	std::regex m_year;
	std::regex m_episode_index;
	std::regex m_resolution;
};

constexpr std::string_view garbage_v{"[](). ,-_"};
[[nodiscard]] constexpr auto is_garbage(char const c) { return garbage_v.contains(c); }

[[nodiscard]] constexpr auto trim_title(std::string_view title) -> std::string_view {
	while (!title.empty() && is_garbage(title.front())) {
		title.remove_prefix(1);
	}
	while (!title.empty() && is_garbage(title.back())) {
		title.remove_suffix(1);
	}
	return title;
}

[[nodiscard]] auto strip_to_title(std::string_view title) -> std::string {
	auto ret = std::string{};
	while (!title.empty()) {
		auto const front = title.front();
		auto bracket_end = std::string_view::npos;
		switch (front) {
		case '[': bracket_end = title.find(']'); break;
		case '(': bracket_end = title.find(')'); break;
		default: break;
		}
		if (bracket_end != std::string_view::npos) {
			title.remove_prefix(bracket_end + 1);
			continue;
		}

		ret.push_back(front);
		title.remove_prefix(1);
	}
	return std::string{trim_title(ret)};
}

[[nodiscard]] auto to_prefix(std::cmatch const& match) {
	return std::string_view{match.prefix().first, match.prefix().second};
}

[[nodiscard]] auto to_prefix_else_suffix(std::cmatch const& match) {
	auto ret = to_prefix(match);
	if (ret.empty()) {
		ret = {match.suffix().first, match.suffix().second};
	}
	return ret;
}

[[nodiscard]] auto to_title_year(std::string_view text) -> TitleYear {
	auto ret = TitleYear{};

	auto match = std::cmatch{};
	if (ComponentMatcher::self().search_resolution(match, text)) {
		text = to_prefix(match);
	}

	if (ComponentMatcher::self().search_year(match, text)) {
		// NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
		auto const year_text = std::string_view{match[0].first, match[0].second};
		ret.year = klib::string_to_number(year_text, 0);
		text = to_prefix_else_suffix(match);
	}

	ret.title = strip_to_title(text);
	return ret;
}

class TitleParser {
  public:
	[[nodiscard]] auto operator()(fs::path const& path) -> TitleInfo {
		m_parent = path.parent_path();

		auto const stem = path.stem().string();
		if (!parse_episode(stem)) {
			parse_title_year(stem);
		}
		return std::move(m_ret);
	}

  private:
	auto parse_episode(std::string_view const stem) -> bool {
		auto match = std::cmatch{};
		if (!ComponentMatcher::self().search_episode_index(match, stem)) {
			return false;
		}

		auto const pre_index = std::string_view{match.prefix().first, match.prefix().second};
		auto const post_index = std::string_view{match.suffix().first, match.suffix().second};

		// NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
		m_ret.episode_index = to_episode_index(std::string_view{match[0].first, match[0].second});
		parse_title_year(pre_index);
		if (m_ret.title.empty() && m_parent.has_parent_path()) {
			auto title_year = to_title_year(m_parent.parent_path().stem().string());
			m_ret.title = std::move(title_year.title);
		}

		auto const title_year = to_title_year(post_index);
		m_ret.episode_title = title_year.title;

		if (!m_ret.year) {
			m_ret.year = title_year.year;
		}

		return true;
	}

	void parse_title_year(std::string_view const stem) {
		auto title_year = to_title_year(stem);
		m_ret.title = std::string{title_year.title};
		m_ret.year = title_year.year;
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
