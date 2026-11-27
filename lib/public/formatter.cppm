export module vifo.formatter;

export import vifo.video;
export import vifo.title_cache;
export import vifo.environment;

import klib.log;

export namespace vifo {
class Formatter {
  public:
	enum class Scope : std::int8_t { Series, Season };

	static constexpr std::string_view subtitles_directory_v{"subs"};

	explicit Formatter(TitleCache& title_cache, Interpolator const& interpolator);

	auto format_directory(VideoDirectory const& directory) -> Manifest;

	std::string_view subtitles_directory{subtitles_directory_v};
	Scope scope{Scope::Series};

  private:
	void format_movie(VideoFile const& video_file);
	void format_episode(VideoFile const& video_file);
	void format_video(VideoFile const& video_file);

	void push_entry(fs::path source, fs::path const& destination_suffix);
	void push_subtitles(fs::path const& video_destination, std::span<VideoFile::Subtitle const> subtitles);
	void push_video(VideoFile const& source, std::string_view interpolated);

	klib::log::Tagged m_log{"Formatter"};

	klib::Ptr<TitleCache> m_title_cache;
	klib::Ptr<Interpolator const> m_interpolator;

	fs::path m_destination_prefix{};
	Environment m_environment{};

	Manifest m_manifest{};
};
} // namespace vifo
