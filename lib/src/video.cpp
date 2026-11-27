module vifo.video;

import vifo.util;

namespace vifo {
namespace {
auto to_subtitle(fs::path const& path) -> VideoFile::Subtitle {
	auto const extension = path.extension().string();
	if (!util::is_subtitle_file(extension)) {
		return {};
	}

	auto ret = VideoFile::Subtitle{.path = fs::weakly_canonical(path)};
	auto const stem = util::cleanup_title_text(path.stem().string());
	auto words = std::views::split(stem, ' ');
	for (auto const& it : words) {
		auto const word = util::trim_brackets(std::string_view{it});
		if (util::iequals(word, "en") || util::iequals(word, "english")) {
			ret.flags |= SubtitleFlag::English;
			break;
		}
	}

	return ret;
}

class VideoDirectoryBuilder {
  public:
	[[nodiscard]] auto operator()(fs::path const& path) -> VideoDirectory {
		if (!fs::is_directory(path)) {
			return {};
		}

		m_ret.path = fs::canonical(path);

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

			return subtitle.title->episode_index == out.title.episode_index;
		};
		std::erase_if(m_subtitles, pred);
	}

	void trim_subtitles() {
		static auto const non_english = [](VideoFile::Subtitle const& subtitle) {
			return (subtitle.flags & SubtitleFlag::English) == SubtitleFlag::None;
		};
		static auto const compare = [](VideoFile::Subtitle const& a, VideoFile::Subtitle const& b) {
			return a.path < b.path;
		};
		for (auto& video : m_ret.files) {
			std::erase_if(video.subtitles, non_english);
			std::ranges::sort(video.subtitles, compare);
		}
	}

	VideoDirectory m_ret{};

	std::vector<Subtitle> m_subtitles{};
};
} // namespace

auto VideoDirectory::from_path(fs::path const& path) -> VideoDirectory {
	if (fs::is_directory(path)) {
		return VideoDirectoryBuilder{}(path);
	}

	if (!fs::is_regular_file(path) || fs::is_symlink(path)) {
		return {};
	}

	auto const extension = path.extension().string();
	if (!util::is_video_file(extension)) {
		return {};
	}

	auto ret = VideoDirectory{.path = path.parent_path()};
	ret.files.push_back(VideoFile{.path = path, .title = TitleInfo::from_filename(path)});

	return ret;
}
} // namespace vifo
