export module vifo.core;

export import vifo.types;
export import klib.core;

export namespace vifo {
namespace fs = std::filesystem;

struct TitleInfo {
	[[nodiscard]] static auto from_filename(fs::path const& path) -> TitleInfo;

	[[nodiscard]] auto is_episode() const -> bool { return episode_index.has_value(); }

	[[nodiscard]] auto to_table() const -> std::string;

	std::string title{};
	std::string title_1{};
	std::optional<EpisodeIndex> episode_index{};
	int year{};
	std::string resolution{};
};

struct VideoFile {
	struct Subtitle {
		fs::path path{};
		SubtitleFlag flags{};
	};

	fs::path path{};
	TitleInfo title{};
	std::vector<Subtitle> subtitles{};
};

struct VideoDirectory {
	[[nodiscard]] static auto from_directory(fs::path const& path) -> VideoDirectory;

	fs::path path{};
	std::vector<VideoFile> files{};
};
} // namespace vifo
