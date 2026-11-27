module vifo.title;

import vifo.util;
import klib.core;

namespace vifo {
namespace {
[[nodiscard]] auto get_matcher() -> util::Matcher const& {
	static auto const s_ret = util::Matcher{};
	return s_ret;
}

[[nodiscard]] auto is_resolution(std::string_view const word) -> bool {
	auto discard = std::string{};
	return get_matcher().match_resolution(word, discard);
}

class TitleInfoBuilder {
  public:
	[[nodiscard]] auto operator()(fs::path const& path) -> TitleInfo {
		auto const stem = util::cleanup_title_text(path.stem().string());
		for (auto const& it : std::views::split(stem, ' ')) {
			auto word = std::string_view{it};

			auto const bracketed = util::starts_with_bracket(word);
			if (bracketed) {
				word = util::trim_brackets(word);
				if (!m_ret.title.empty()) {
					m_skip_titles = true;
				}
			}

			if (is_regex_match(word)) {
				continue;
			}

			if (bracketed) {
				continue;
			}

			join_word(word);
		}
		return std::move(m_ret);
	}

  private:
	[[nodiscard]] auto is_regex_match(std::string_view const word) -> bool {
		if (is_episode_id(word)) {
			return true;
		}

		if (is_year(word)) {
			if (!m_ret.title.empty()) {
				m_skip_titles = true;
			}
			return true;
		}

		if (!is_resolution(word)) {
			return false;
		}

		m_skip_titles = true;
		return true;
	}

	auto is_episode_id(std::string_view const word) -> bool {
		auto episode_index = EpisodeIndex{};
		if (!get_matcher().match_episode_index(word, episode_index)) {
			return false;
		}

		m_ret.episode_index = episode_index;
		return true;
	}

	auto is_year(std::string_view const word) -> bool { return get_matcher().match_year(word, m_ret.year); }

	void join_word(std::string_view const word) {
		if (m_skip_titles) {
			return;
		}
		if (word == "-") {
			return;
		}

		if (!m_ret.title.empty() && m_ret.episode_index) {
			util::join_to(m_ret.title_1, word);
		} else {
			util::join_to(m_ret.title, word);
		}
	}

	TitleInfo m_ret{};
	bool m_skip_titles{};
};
} // namespace

auto TitleInfo::from_filename(fs::path const& path) -> TitleInfo { return TitleInfoBuilder{}(path); }

auto TitleInfo::to_table() const -> std::string {
	auto table = klib::TextTable::Builder{}.add_column("key").add_column("value").build();

	auto row = std::vector<std::string>{};
	row = {"title", title};
	table.push_row(std::move(row));
	row = {"title_1", title_1};
	table.push_row(std::move(row));
	row = {"index", episode_index ? std::format("{}", *episode_index) : std::string{}};
	table.push_row(std::move(row));
	row = {"year", std::format("{}", year)};
	table.push_row(std::move(row));

	return table.serialize();
}
} // namespace vifo
