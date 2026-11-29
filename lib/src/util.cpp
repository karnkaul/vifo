module vifo.util;

import klib.cli;

namespace vifo {
namespace util {
namespace {
[[nodiscard]] auto create_regex_matcher(std::string_view const pattern) -> RegexMatcher {
	auto matcher = util::RegexMatcher::create(pattern);
	if (!matcher) {
		throw std::runtime_error{matcher.error().message};
	}
	return std::move(*matcher);
}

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

auto RegexMatcher::create(std::string_view const pattern) -> Result<RegexMatcher> {
	auto ret = RegexMatcher{};
	return ret.set_pattern(pattern).transform([&] {
		return std::move(ret);
	});
}

auto RegexMatcher::set_pattern(std::string_view const pattern) -> Result<void> {
	try {
		m_regex = std::regex{pattern.data(), pattern.size()};
	} catch (std::regex_error const& e) {
		return to_error(Error::Type::Regex, e.what());
	}
	return {};
}

auto RegexMatcher::get_matches_to(std::vector<std::string>& out, std::string_view text) const -> bool {
	out.clear();
	auto cmatch = get_cmatch(text);
	if (cmatch.size() < 2) {
		return false;
	}

	auto const span = std::span{cmatch}.subspan(1);
	out.append_range(span);
	return true;
}

auto RegexMatcher::get_matches(std::string_view text) const -> std::vector<std::string> {
	auto ret = std::vector<std::string>{};
	get_matches_to(ret, text);
	return ret;
}

auto RegexMatcher::get_match(std::string_view text) const -> std::string {
	auto cmatch = get_cmatch(text);
	if (cmatch.size() < 2) {
		return {};
	}
	return cmatch[1]; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
}

auto RegexMatcher::get_cmatch(std::string_view const text) const -> std::cmatch {
	auto ret = std::cmatch{};
	auto const* text_end = text.data() + text.size();
	if (!std::regex_match(text.data(), text_end, ret, m_regex)) {
		return {};
	}
	return ret;
}

Matcher::Matcher() noexcept(false)
	: m_episode_id(create_regex_matcher(R"([Ss](\d{2})[Ee](\d{2}))")),
	  m_year(create_regex_matcher(R"(([1-9]\d{3}))")),
	  m_resolution(create_regex_matcher(R"(([1-9]\d{2}(?:\d)?[pi]))")) {}

auto Matcher::match_episode_index(std::string_view const text, EpisodeIndex& out_index) const -> bool {
	if (text.empty() || !m_episode_id.get_matches_to(m_matches, text) || m_matches.size() != 2) {
		return false;
	}

	out_index.season = klib::string_to_number(m_matches.at(0), 0);
	out_index.episode = klib::string_to_number(m_matches.at(1), 0);

	return true;
}

auto Matcher::match_year(std::string_view const text, int& out_year) const -> bool {
	if (text.empty()) {
		return false;
	}

	auto const match = m_year.get_match(text);
	if (match.empty()) {
		return false;
	}

	out_year = klib::string_to_number(match, 0);
	return true;
}

auto Matcher::match_resolution(std::string_view text, std::string& out_resolution) const -> bool {
	if (text.empty()) {
		return false;
	}

	auto match = m_resolution.get_match(text);
	if (match.empty()) {
		return false;
	}

	out_resolution = std::move(match);
	return true;
}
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

auto util::set_entry_flags(Manifest& out) -> EntryFlag {
	auto ret = EntryFlag::None;

	auto counts = std::unordered_map<fs::path, int>{};
	for (auto& entry : out.entries) {
		entry.flags = EntryFlag::None;
		auto& count = counts[entry.destination];
		++count;
		if (count > 1) {
			ret |= EntryFlag::Duplicate;
		}
	}

	auto err = std::error_code{};
	for (auto& entry : out.entries) {
		auto const destination = out.destination_root / entry.destination;
		if (fs::exists(destination, err)) {
			entry.flags |= EntryFlag::Exists;
			ret |= EntryFlag::Exists;
		}
		if (counts[entry.destination] > 1) {
			entry.flags |= EntryFlag::Duplicate;
		}
	}

	return ret;
}

auto util::to_entry_list(Manifest const& manifest) -> EntryList {
	auto map = std::flat_map<fs::path, std::vector<RenameEntry>>{};
	for (auto const& in : manifest.entries) {
		auto const source = manifest.source_root / in.source;
		auto const destination = manifest.destination_root / in.destination;
		auto split_paths = split_common_ancestor(source, destination);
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
