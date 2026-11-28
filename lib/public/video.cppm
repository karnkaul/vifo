export module vifo.video;

export import vifo.title_info;

export namespace vifo {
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
	[[nodiscard]] static auto from_path(fs::path const& path) -> VideoDirectory;

	fs::path path{};
	std::vector<VideoFile> files{};
};
} // namespace vifo
