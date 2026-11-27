module vifo.core;

import vifo.util;
import klib.core;

#pragma region Title

namespace vifo {
namespace {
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

[[nodiscard]] auto get_matcher() -> util::Matcher const& {
	static auto const s_ret = util::Matcher{};
	return s_ret;
}

[[nodiscard]] auto cleanup_title_text(std::string_view const text) -> std::string {
	auto ret = std::string{text};
	std::ranges::replace(ret, '.', ' ');
	std::ranges::replace(ret, '_', ' ');
	return ret;
}

class TitleInfoBuilder {
  public:
	[[nodiscard]] auto operator()(fs::path const& path) -> TitleInfo {
		auto const stem = cleanup_title_text(path.stem().string());
		for (auto const& it : std::views::split(stem, ' ')) {
			auto word = std::string_view{it};

			auto const bracketed = starts_with_bracket(word);
			if (bracketed) {
				word = trim_brackets(word);
				if (!m_ret.title.empty()) {
					m_skip_titles = true;
				}
			}

			if (is_next_season(word)) {
				continue;
			}
			if (is_season(word)) {
				continue;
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
	auto is_next_season(std::string_view const word) -> bool {
		if (!m_next_is_season) {
			return false;
		}

		m_next_is_season = false;
		m_ret.season_id = klib::string_to_number(word, 0);
		return true;
	}

	auto is_season(std::string_view word) -> bool {
		if (word.front() != 'S' && word.front() != 's') {
			return false;
		}
		word.remove_prefix(1);
		if (word != "eason") {
			return false;
		}

		m_next_is_season = true;
		return true;
	}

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
		return get_matcher().match_episode_id(word, m_ret.season_id, m_ret.episode_id);
	}

	auto is_year(std::string_view const word) -> bool { return get_matcher().match_year(word, m_ret.year); }

	auto is_resolution(std::string_view const word) -> bool {
		return get_matcher().match_resolution(word, m_ret.resolution);
	}

	void join_word(std::string_view const word) {
		if (m_skip_titles) {
			return;
		}
		if (word == "-") {
			return;
		}

		if (!m_ret.title.empty() && m_ret.episode_id) {
			util::join_to(m_ret.title_1, word);
		} else {
			util::join_to(m_ret.title, word);
		}
	}

	TitleInfo m_ret{};
	bool m_skip_titles{};
	bool m_next_is_season{};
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
	row = {"season", std::format("{}", season_id)};
	table.push_row(std::move(row));
	row = {"episode", std::format("{}", episode_id)};
	table.push_row(std::move(row));
	row = {"year", std::format("{}", year)};
	table.push_row(std::move(row));
	row = {"resolution", resolution};
	table.push_row(std::move(row));

	return table.serialize();
}
} // namespace vifo

#pragma endregion

#pragma region Video

namespace vifo {
namespace {
auto to_subtitle(fs::path const& path) -> VideoFile::Subtitle {
	auto const extension = path.extension().string();
	if (!util::is_subtitle_file(extension)) {
		return {};
	}

	auto ret = VideoFile::Subtitle{.path = fs::weakly_canonical(path)};
	auto const stem = cleanup_title_text(path.stem().string());
	auto words = std::views::split(stem, ' ');
	for (auto const& it : words) {
		auto const word = trim_brackets(std::string_view{it});
		if (util::iequals(word, "en") || util::iequals(word, "english")) {
			ret.flags |= SubtitleFlag::English;
			break;
		}
	}

	return ret;
}

class VideoDirectoryBuilder {
  public:
	[[nodiscard]] auto operator()(fs::path path) -> VideoDirectory {
		if (!fs::is_directory(path)) {
			return {};
		}

		m_ret.path = std::move(path);

		collect_files();
		triage_subtitles();
		trim_subtitles();

		return std::move(m_ret);
	}

  private:
	struct Subtitle {
		fs::path path{};
		std::string stem{};
		std::optional<TitleInfo> title{};
	};

	void collect_files() {
		auto err = std::error_code{};
		for (auto const& it : fs::recursive_directory_iterator{m_ret.path, err}) {
			if (it.is_directory(err) || it.is_symlink(err) || !it.is_regular_file(err)) {
				continue;
			}

			auto const extension = it.path().extension().string();
			if (util::is_subtitle_file(extension)) {
				m_subtitles.push_back(Subtitle{.path = it.path()});
				continue;
			}

			if (!util::is_video_file(extension)) {
				continue;
			}

			auto relative = fs::relative(it.path(), m_ret.path).generic_string();
			util::to_lower(relative);
			if (relative.contains("sample") || relative.contains("clip")) {
				continue;
			}

			auto video = VideoFile{.path = it.path()};
			video.title = TitleInfo::from_filename(video.path);

			m_ret.files.push_back(std::move(video));
		}
	}

	void triage_subtitles() {
		if (m_ret.files.empty()) {
			return;
		}

		if (m_ret.files.size() == 1) {
			auto& video = m_ret.files.front();
			video.subtitles.reserve(m_subtitles.size());
			for (auto& subtitle : m_subtitles) {
				video.subtitles.push_back(to_subtitle(subtitle.path));
			}

			return;
		}

		for (auto& video : m_ret.files) {
			triage_subtitles(video);
		}
	}

	void triage_subtitles(VideoFile& out) {
		auto const video_stem = out.path.stem().generic_string();
		auto const pred = [&](Subtitle& subtitle) {
			if (subtitle.stem.empty()) {
				subtitle.stem = subtitle.path.stem().generic_string();
			}
			if (subtitle.stem.contains(video_stem)) {
				out.subtitles.push_back(to_subtitle(subtitle.path));
				return true;
			}

			if (!out.title.is_episode()) {
				return false;
			}

			if (!subtitle.title) {
				subtitle.title = TitleInfo::from_filename(subtitle.path);
			}
			if (!subtitle.title->is_episode()) {
				return false;
			}

			return subtitle.title->season_id == out.title.season_id &&
				   subtitle.title->episode_id == out.title.episode_id;
		};
		std::erase_if(m_subtitles, pred);
	}

	void trim_subtitles() {
		static auto const pred = [](VideoFile::Subtitle const& subtitle) {
			return (subtitle.flags & SubtitleFlag::English) == SubtitleFlag::None;
		};
		for (auto& video : m_ret.files) {
			if (video.subtitles.size() < 2) {
				continue;
			}

			std::erase_if(video.subtitles, pred);
		}
	}

	VideoDirectory m_ret{};

	std::vector<Subtitle> m_subtitles{};
};
} // namespace

auto VideoDirectory::from_directory(fs::path const& path) -> VideoDirectory { return VideoDirectoryBuilder{}(path); }
} // namespace vifo

#pragma endregion
